#include "EntryPoints.hpp"

#include <print>
#include <string_view>

int main(int argc, char** argv, char** envp) {
    const std::string_view path = argc > 0 && argv[0] ? argv[0] : "";
    const auto             name = path.substr(path.find_last_of('/') + 1);

    static constexpr struct {
        std::string_view name;
        int (*entry)(int, char**, char**);
    } tools[] = {
        {"hyprland-dialog", hyprlandDialogMain},
        {"hyprland-donate-screen", hyprlandDonateScreenMain},
        {"hyprland-update-screen", hyprlandUpdateScreenMain},
        {"hyprland-welcome", hyprlandWelcomeMain},
        {"hyprland-run", hyprlandRunMain},
    };

    for (const auto& tool : tools) {
        if (name == tool.name)
            return tool.entry(argc, argv, envp);
    }

    std::print(stderr, "Invoke through one of:");
    for (const auto& tool : tools)
        std::print(stderr, " {}", tool.name);
    std::println(stderr, "");
    return 1;
}
