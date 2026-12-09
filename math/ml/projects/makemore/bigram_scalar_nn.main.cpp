
#include <random>

#include <cstdio>

#include "./common.h"
#include "./../../expr/expr.h"
#include "./../../mlp/mlp.h"
#include "./../../model/model.h"
#include "./../../model/loss_functions.h"
#include "no_stl/vector/vector.h"
#include "no_stl/string/string.h"
#include "no_stl/system/file/file_utils.h"
#include "no_stl/result/error.h"
#include "no_stl/span/span.h"
#include "no_stl/math/functions.h"
#include "cpp_tools/main.h"
namespace mto::math::ml::projects::makemore::bigram_scalar_nn {
namespace common = mto::math::ml::projects::makemore::common;
namespace expr = mto::math::ml::expr::expr;
namespace mlp = mto::math::ml::mlp::mlp;
using mto::math::ml::model::model::real_t;
namespace model = mto::math::ml::model::model;
namespace loss_functions = mto::math::ml::model::loss_functions;
using mto::no_stl::vector::vector::vector_t;
using mto::no_stl::string::string::string_t;
namespace file_utils = mto::no_stl::system::file::file_utils;
using mto::no_stl::result::error::result_t;
using mto::no_stl::result::error::error_t;
using mto::no_stl::result::error::empty_t;
using mto::no_stl::span::span::cspan_t;
using mto::no_stl::math::functions::min;
}
#include "cpp_tools/defines.h"
namespace mto::math::ml::projects::makemore::bigram_scalar_nn {

using namespace common;

/**
 * Legacy pur scalar neuron network model (no tensor).
 * Uses the abstractions of a 'model' , 'loss', predictor, etc.
 */

// samples adapted to nll loss function:
//  X: one hot encoding
//  Y: {index}
vector_t<model::fsample_t>
to_samples(vector_t<bigram_t> const &bigrams) {
  vector_t<model::fsample_t> samples;
  for (let &b : bigrams) {
    samples.push_back({char_one_hot(b[0]), {to_findex(b[1])}});
  }
  return samples;
}

// model: precicts the probability of each possible character
//        using a simple linear neuron layers, with one-hot encoding.
vector_t<real_t>
predicts(cspan_t<real_t> W, cspan_t<real_t> X, expr::ops_t ops) {
  vector_t<real_t> Y;
  mlp::layer_t layer(num_chars, num_chars, mlp::activation_t::linear, W, ops);
  return softmax(layer.eval(X));
}

vector_t<float>
get_init_parameters_values() {
  vector_t<float> values;
  mlp::layer_t::get_init_parameters_values(num_chars, num_chars, values);
  return values;
}

std::mt19937 gen(0);

size_t sample(vector_t<float> const &probs) {
  std::discrete_distribution<size_t> dist(probs.begin(), probs.end());
  return dist(gen);
}

/**
 * This version is fully 'flattened' to floats, which makes
 * the expression compilation very slow with the full set of
 * samples.
 */
result_t<> run(int argc, char const **argv) {
  if (argc != 2) {
    return error_t{"invalid usage"};
  }

  let words = GET_RES(file_utils::read_lines(argv[1]));
  let bigrams = extract_bigrams(words.span_of().slice(0, min(int(words.size()), 100)));

  if (false) {
    for (let &b : bigrams.span_of().slice(0, 10)) {
      let c0 = to_char(to_findex(b[0]));
      let c1 = to_char(to_findex(b[1]));
      printf("%c%c\n", c0, c1);
    }
  }

  let samples = to_samples(bigrams);

  let model = model::model_t{predicts,
                             get_init_parameters_values,
                             get_init_parameters_values().size(), num_chars};

  let loss = loss_functions::get_nll_loss();

  let scheduler = model::basic_scheduler_t{10, 10};

  let on_iteration = [&](model::iteration_cb_data_t const &data) {
    printf("loss: %f\n", data.loss);
  };

  let init_params = model.get_init_parameters_values();

  let params = fit_model(model, loss, init_params,
                         samples, scheduler, on_iteration);

  let predictor = model::build_predictor(model, params);

  for (int w = 0; w < 20; ++w) {
    auto c = begin;
    while (c != end) {
      printf("%c", c);
      let probs = predictor(char_one_hot(c));
      c = to_char(sample(probs));
    }
    printf("%c\n", c);
  }

  return empty_t{};
}

MAIN(argc, argv) {
  let res = run(argc, argv);
  if (!res) {
    fprintf(stderr, "Error: %s\n", res.get_error().msg.c_str_host().c_str());
    return 1;
  }
  return 0;
}

}
