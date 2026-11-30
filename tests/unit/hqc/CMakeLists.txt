target_sources(pq_unit_tests PRIVATE arithmetic_test.cpp code_test.cpp pke_test.cpp kat_test.cpp kem_test.cpp)
if(CMAKE_BUILD_TYPE STREQUAL "Release")
  target_sources(pq_unit_tests PRIVATE property_test.cpp)
endif()
