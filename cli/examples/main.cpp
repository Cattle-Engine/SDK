#include "ce_cli/application.hpp"

int main(int argc, const char** argv) {
    CLI::Application app("demo", "Example ce_cli program");

    app.Command("greet", "Say hello", [&](const CLI::Arguments& args) {
        app.Output().Log("greeting...");
        for (int i = 0; i < args.Get<int>("count"); ++i) {
            app.Output().Row({{"message", "Hello, " + args.Get<std::string>("name")}});
        }
        app.Output().Set("shout", args.GetOr<bool>("shout", false));
        return 0;
    })
    .RequiredOption("name", "Who to greet", 'n')
    .Option("count", "How many times", 'c').Default("1")
    .Flag("shout", "Just a demo flag", 's');

    return app.Run(argc, argv);
}
