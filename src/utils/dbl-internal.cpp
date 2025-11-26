#include <utils/dbl-internal.h>

namespace dbl::internal {

Matrix BuildEmptyMatrix(std::size_t XN1, std::size_t XN2, std::size_t XN3) {
  Matrix data;
  data.reserve(XN3);
  for (std::size_t k = 0; k < XN3; ++k) {
    std::vector<std::vector<Cell>> jrow;
    jrow.reserve(XN2);
    data.emplace_back(std::move(jrow));

    for (std::size_t j = 0; j < XN2; ++j) {
      std::vector<Cell> irow;
      irow.reserve(XN1);
      data.back().emplace_back(std::move(irow));

      for (std::size_t i = 0; i < XN1; ++i) {
        Cell cell(i, j, k);
        data.back().back().push_back(cell);
      }
    }
  }

  return data;
}

} // namespace dbl::internal
