# mto-ml

[mto-ml] is a work in progress c++ machine learning library entirely written by hand.

*Note: It is a snapshot extracted from a much larger monorepo with its own base code and CI.*

Although originally designed for educational purposes, its goal is:
- to serve as a tool that can be used in practice with reasonable performance
- to be capable of modeling state-of-the-art models

## Features:

- symbolic expressions recorded in a DAG (`expr/`) from c++ expressions
- support for tensor expressions
- strongly typeded scalar & matrix c++ handle for DAG expression building
- forward eval + backward autodiff on that DAG, interpreted or JIT-compiled to C (`expr/compiler/`)
  (JIT DAG -> C source is scalar only)
- model training loop with gradient descent and lr schedulers (`model/`)
- built-in helpers for losses: MSE, binary NLL, multi-class NLL
- MultiLayerPerceptron on top of all that (`mlp/`)

## Examples:
makemore-style examples: bigram name generator works, MLP version is a WIP (`projects/makemore/`)
[full example](math/ml/projects/makemore/bigram_tensor_nn.main.cpp)

```c++
/**
 * Linear char prediction model using matrices and lookup operations for efficiency
 * [full example](math/ml/projects/makemore/bigram_tensor_nn.main.cpp)
 */
typedef array_t<char, size_t, 2> bigram_t;
static constexpr size_t num_chars = 28; // with < and > for word begin / end

result_t<> run_lookup(vector_t<bigram_t> const &bigrams) {
  auto const b = int(bigrams.size()); // batch size

  // Dag host declaration.
  auto dag = dag::dag_t{};
  // `ops` is used for free floating functions (such as new variable creation)
  auto ops = expr::ops_t{&dag};

  ////////////////////
  // Model description
  // (X, Y) == (char -> next char), used as indices
  auto const Ix = ops.idx_vec(b); // array of indices: the input chars
  auto const Iy = ops.idx_mat(b, 1); // array of indices: the predicted chars (we use a column matrix to use it with `take_along_axis`)
  // `W`: the matrix of logits. row `i` represents the logits
  // used to predict the next char of char `i`.
  auto const W = ops.mat(28, 28, false);

  // take one row per input char: use 'gather' (operator[])
  auto const Logits = W[Ix];
  CHECK(Logits.shape == shape({b, 28}));
  auto const Logits_exp = exp(Logits); // (b, 28)
  auto const Probas = Logits_exp / sum_last_dim(Logits_exp);
  CHECK(Probas.shape == shape({b, 28}));
  // selects the cols of Probas
  auto const Likelyhoods = -log(Probas.take_along_axis(1, Iy));
  CHECK(Likelyhoods.shape == shape({b, 1}));
  auto const Loss = sum_all_dims(Likelyhoods) / ops.const_mat({{float(b)}});
  CHECK(Loss.shape == shape({1, 1}));

  ////////////////////
  // Model evaluation
  auto const p_dag_eval = dag_eval::create_dag_evaluator(&dag);
  auto const p_values = p_dag_eval->allocate();

  // host handles to the data, to fill/retrieve data
  auto X_values = p_values->get_ivec(Ix.id);
  auto Y_values = p_values->get_imat(Iy.id);

  for (auto const i_b : bigrams.foreach_index()) {
    X_values(i_b) = common::to_index(bigrams[i_b][0]);
    Y_values(i_b, 0) = common::to_index(bigrams[i_b][1]);
  }

  auto W_values = p_values->get_fmat(W.id);
  init_logits_weights(W_values);

  auto &loss = p_values->get_fmat(Loss.id)(0, 0);

  auto const p_bw_grad_values = p_dag_eval->allocate();
  auto &dloss = p_bw_grad_values->get_fmat(Loss.id)(0, 0);
  auto dW = p_bw_grad_values->get_fmat(W.id);

  // sipmle gradient descent
  fit_matrix_model(*p_dag_eval, *p_values, *p_bw_grad_values,
                   loss, dloss, W_values, dW, 100, 50.f);

  // makes a few word predictions
  make_predictions(W_values, 10, 0);

  return empty_t{};
}
```

## License

GPL v3.

