#include "LinearAlgebra/vector.hpp"

using namespace LinearAlgebra;

int
main()
{
  Vector<Tiny_Vector<int, 2>> V1(3);

  std::cout << V1 << std::endl;

  std::cout << "================================================================" << std::endl;

  // Vectors cannot be resized: give each block its size at
  // construction
  std::vector<Vector<int>> blocks;
  blocks.emplace_back(0);
  blocks.emplace_back(2);
  blocks.emplace_back(3);
  blocks[1] = 1;
  blocks[2] = 0;
  auto V2   = create_vector(std::move(blocks));

  std::cout << V2 << std::endl;

  // For the moment compile time error, as we do not support block operations
  // assign(V1, 2);

  std::cout << V2 << std::endl;
}
