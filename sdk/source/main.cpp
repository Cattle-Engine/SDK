#include <ce_cli/application.hpp>



int main(const int argc, const char** argv) {
    CLI::Application app("CE SDK Manager", "Manages toolchain installations for CE");

    

    app.Run(argc, argv);   
}