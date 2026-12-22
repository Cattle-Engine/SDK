#include <cstdlib>
#include <string>
#include <SDL3/SDL_messagebox.h>
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic pop

#include <SDL3/SDL.h>

void ShowError(const std::string& msg) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Cattle Engine: Fatal Error!", msg.c_str(), nullptr);
}

namespace CE::Misc {
    bool ShowErrorMessageBox(const std::string& source, const std::string& message) {
        std::string full_title = source + "Error";

        return SDL_ShowSimpleMessageBox(
            SDL_MESSAGEBOX_ERROR, 
            full_title.c_str(), 
            message.c_str(),
            nullptr
        );
    }
}
