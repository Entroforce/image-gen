#pragma once

#include <vector>

namespace dbl::internal {

using ValueUnit = double;

struct Value {
  ValueUnit rho;
  ValueUnit velocity;
};

class Cell {
public:
  Cell(std::size_t i, std::size_t j, std::size_t k)
      : value(Value{0, 0}), i(i), j(j), k(k) {}

  Value value;
  std::size_t i;
  std::size_t j;
  std::size_t k;
};

struct Chart {
  std::vector<Value> data;
  Value min;
  Value max;
};

using Matrix = std::vector<std::vector<std::vector<Cell>>>;

Matrix BuildEmptyMatrix(std::size_t XN1, std::size_t XN2, std::size_t XN3);

} // namespace dbl::internal
