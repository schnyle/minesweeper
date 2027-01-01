#include "app/app.hpp"
#include "config/config.hpp"

#include <cstdlib>
#include <exception>
#include <iostream>

int main()
{
  try
  {
    Config config;
    App app(config);
    app.run();
  }
  catch (const std::exception &e)
  {
    std::cerr << e.what() << "\n";
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
