#include <cstdio>
#include <random>

#include "./common.h"
#include "./../../expr/expr.h"
#include "./../../expr/dag.h"
#include "./../../expr/dag_eval.h"
#include "./../../expr/values.h"
#include "cpp_tools/main.h"
#include "no_stl/result/error.h"
#include "no_stl/system/file/file_utils.h"
#include "no_stl/math/functions.h"
#include "no_stl/vector/vector.h"
namespace mto::math::ml::projects::makemore::bigram_tensor_nn {
namespace common = mto::math::ml::projects::makemore::common;
namespace expr = mto::math::ml::expr::expr;
namespace dag = mto::math::ml::expr::dag;
namespace dag_eval = mto::math::ml::expr::dag_eval;
namespace values = mto::math::ml::expr::values;
using mto::no_stl::result::error::result_t;
using mto::no_stl::result::error::error_t;
using mto::no_stl::result::error::empty_t;
namespace file_utils = mto::no_stl::system::file::file_utils;
using mto::no_stl::math::functions::min;
using mto::no_stl::vector::vector::vector_t;
}
#include "cpp_tools/defines.h"
namespace mto::math::ml::projects::makemore::bigram_tensor_nn {

/**
 * Tensor (matrices are enough) based model of character prediction. 
 * 2 flavors are implemented:
 *  - one hot encoding: only requires matrix operations
 *  - lookup based (much faster): requires row and element selection operations
 *
 * Does not use a formal notion of model or predictor: we just
 * build the model expression and fit the data with a trivial
 * gradient descent defined here.
 */

typedef expr::mat_t::shape_t shape_t;
using common::bigram_t;

shape_t shape(shape_t x) {
  return x;
}

// Generically fits a model whose weights is in a matrix shape.
// TODO: to be generalized: we may create an abstraction for
//       'parameters' with registration, to handle any type of
//       parameters (even composite types)
void fit_matrix_model(dag_eval::evaluator_t &dag_eval,
                      dag_eval::dag_data_t &values,
                      dag_eval::dag_data_t &bw_grad_values,
                      float &loss,             // points inside `values`
                      float &dloss,            // points inside `bw_grad_values`
                      values::fmat_t W_values, // points inside `values`
                      values::fmat_t dW,       // points inside `bw_grad_values`
                      int32_t max_epochs,
                      float learning_rate) {
  for (int e = 0; e < max_epochs; ++e) {
    let eval_res = dag_eval.eval(values);
    CHECK(eval_res);
    printf("%d: %f\n", e, loss);
    bw_grad_values.zero();
    dloss = 1;
    let bw_grad_eval_res = dag_eval.eval_bw_grad(values, bw_grad_values);
    CHECK(bw_grad_eval_res);
    for (int32_t i = 0; i < W_values.shape[0]; ++i) {
      for (int32_t j = 0; j < W_values.shape[1]; ++j) {
        W_values(i, j) -= dW(i, j) * learning_rate;
      }
    }
  }
}

void init_logits_weights(values::fmat_t W_values) {
  for (int32_t i = 0; i < W_values.shape[0]; ++i) {
    for (int32_t j = 0; j < W_values.shape[1]; ++j) {
      W_values(i, j) = 1.f / 28.f;
    }
  }
}

void make_predictions(values::fmat_t W_values,
                      int32_t num_words, int32_t seed) {
  std::mt19937 gen(seed);

  let sample = [&gen](vector_t<float> const &probs) -> size_t {
    std::discrete_distribution<size_t> dist(probs.begin(), probs.end());
    return dist(gen);
  };

  for (auto w = 0; w < num_words; ++w) {
    auto c = common::begin;
    while (c != common::end) {
      printf("%c", c);
      // probs for char c = softmax(W(c, :))
      vector_t<float> probs;
      float sum_exp = 0.f;
      for (int32_t j = 0; j < W_values.shape[1]; ++j) {
        sum_exp += std::exp(W_values(common::to_index(c), j));
      }
      for (int32_t j = 0; j < W_values.shape[1]; ++j) {
        probs.push_back(std::exp(W_values(common::to_index(c), j)) / sum_exp);
      }
      CHECK(probs.size() == 28);
      c = common::to_char(sample(probs));
    }
    printf("%c\n", c);
  }
}

// model: precicts the probability of each possible character
//        using a simple linear neuron layers, with one-hot encoding.
//        This can be implemented with matrix operations only.
result_t<> run_one_hot(vector_t<bigram_t> const &bigrams) {
  let b = int(bigrams.size()); // batch size

  ////////////////////
  // Model description
  // X, Y: one hot encoded (char -> next char)

  auto dag = dag::dag_t{};
  auto ops = expr::ops_t{&dag};
  let X = ops.mat(b, 28);
  let Y = ops.mat(b, 28);
  // in practice, the one hot encoding acts as a lookup
  // to the good row of W. The row 'c' W(c, :) is the "probability"
  // (logits in fact) of each next caracter of 'c'.
  let W = ops.mat(28, 28, false);
  let Logits = X * W; // (b, 28)
  CHECK(Logits.shape == shape({b, 28}));

  // Loss = cross entropy (CE), which is natural for one hot encoding of Y
  let Logits_exp = exp(Logits); // (b, 28)
  // TODO:
  //  - softmax helper
  //  - merge softmax & Logits to avoid exp
  let Probas = Logits_exp / sum_last_dim(Logits_exp);
  CHECK(Probas.shape == shape({b, 28}));

  // cross entropy computing. In practice, the one hot encoding
  // of `Y` acts as a lookup to the good col of `Proba`
  let Likelyhoods = -Y % log(Probas);
  CHECK(Likelyhoods.shape == shape({b, 28}));
  // the loss for one sample is the sum over all Likelyhoods
  // (i.e. this is the cross entropy)
  // the loss for the whole batch is the sum over all samples,
  // => so we just have to sum over the whole matrix.
  //    (and normalize on the batch size)
  let Loss = sum_all_dims(Likelyhoods) / ops.const_mat({{float(b)}});
  CHECK(Loss.shape == shape({1, 1}));

  ////////////////////
  // Model evaluation
  let p_dag_eval = dag_eval::create_dag_evaluator(&dag);
  let p_values = p_dag_eval->allocate();
  // set samples (X Y) one and for all
  auto X_values = p_values->get_fmat(X.id);
  auto Y_values = p_values->get_fmat(Y.id);
  for (let &i_bigram : bigrams.foreach_index()) {
    let x_one_hot = common::char_one_hot(bigrams[i_bigram][0]);
    let y_one_hot = common::char_one_hot(bigrams[i_bigram][1]);
    for (let k : x_one_hot.foreach_index()) {
      X_values(i_bigram, k) = x_one_hot[k];
      Y_values(i_bigram, k) = y_one_hot[k];
    }
  }

  auto W_values = p_values->get_fmat(W.id);
  init_logits_weights(W_values);

  auto &loss = p_values->get_fmat(Loss.id)(0, 0);

  let p_bw_grad_values = p_dag_eval->allocate();
  auto &dloss = p_bw_grad_values->get_fmat(Loss.id)(0, 0);
  auto dW = p_bw_grad_values->get_fmat(W.id);

  fit_matrix_model(*p_dag_eval, *p_values, *p_bw_grad_values,
                   loss, dloss, W_values, dW, 100, 50.f);

  make_predictions(W_values, 10, 0);

  return empty_t{};
}

/**
 * same model as `run_one_hot`, but using lookup instead.
 *  - slice gather (index selection) to create the input: select rows
 *  - take_along_axis (element selection) to filter the
 *    the predicted char: filter cols
 */
result_t<> run_lookup(vector_t<bigram_t> const &bigrams) {
  let b = int(bigrams.size()); // batch size

  ////////////////////
  // Model description
  // X, Y: (char -> next char), used as indices
  auto dag = dag::dag_t{};
  auto ops = expr::ops_t{&dag};
  let W = ops.mat(28, 28, false);
  let Ix = ops.idx_vec(b);
  // take_along_axis wants a matrix
  let Iy = ops.idx_mat(b, 1);
  // take one row per input char
  let Logits = W[Ix];
  CHECK(Logits.shape == shape({b, 28}));
  let Logits_exp = exp(Logits); // (b, 28)
  let Probas = Logits_exp / sum_last_dim(Logits_exp);
  CHECK(Probas.shape == shape({b, 28}));
  // selects the cols of Probas
  let Likelyhoods = -log(Probas.take_along_axis(1, Iy));
  CHECK(Likelyhoods.shape == shape({b, 1}));
  let Loss = sum_all_dims(Likelyhoods) / ops.const_mat({{float(b)}});
  CHECK(Loss.shape == shape({1, 1}));

  ////////////////////
  // Model evaluation
  let p_dag_eval = dag_eval::create_dag_evaluator(&dag);
  let p_values = p_dag_eval->allocate();

  auto X_values = p_values->get_ivec(Ix.id);
  auto Y_values = p_values->get_imat(Iy.id);

  for (let i_b : bigrams.foreach_index()) {
    X_values(i_b) = common::to_index(bigrams[i_b][0]);
    Y_values(i_b, 0) = common::to_index(bigrams[i_b][1]);
  }

  auto W_values = p_values->get_fmat(W.id);
  init_logits_weights(W_values);

  auto &loss = p_values->get_fmat(Loss.id)(0, 0);

  let p_bw_grad_values = p_dag_eval->allocate();
  auto &dloss = p_bw_grad_values->get_fmat(Loss.id)(0, 0);
  auto dW = p_bw_grad_values->get_fmat(W.id);

  fit_matrix_model(*p_dag_eval, *p_values, *p_bw_grad_values,
                   loss, dloss, W_values, dW, 100, 50.f);

  make_predictions(W_values, 10, 0);

  return empty_t{};
}

result_t<> run(int argc, char const **argv) {
  let words = GET_RES(file_utils::read_lines(argv[1]));
  let bigrams = common::extract_bigrams(words.span_of().slice(0, min(int(words.size()), 100)));
  // let bigrams = common::extract_bigrams(words);
  printf("num bigrams: %d\n", int(bigrams.size()));

  GET_RES(run_one_hot(bigrams));
  GET_RES(run_lookup(bigrams));
  return empty_t{};
}

MAIN(argc, argv) {
  // TODO:
  //  - example 1: matrix model with one hot encoding
  //  - example 2: matrix model with lookup table
  let res = run(argc, argv);
  if (!res) {
    fprintf(stderr, "Error: %s\n", res.get_error().msg.c_str_host().c_str());
    return 1;
  }
  return 0;
}

}
