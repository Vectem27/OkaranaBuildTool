#include "BuildCmd.hpp"

int main(int argc, char** argv)
{
    CLI::App app{"App description"};
    BuildCmd buildCmd(&app);

    CLI11_PARSE(app, argc, argv);

    return EXIT_SUCCESS;
}