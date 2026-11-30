#pragma once
#include <optional>
#include <filesystem>
namespace gill {
    namespace FilePicker {
        std::optional<std::filesystem::path> PickImageFile();
        std::optional<std::filesystem::path> PickModelFile();
    }
}