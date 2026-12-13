#include "ce_bspc/io/map_document.hpp"
#include "ce_bspc/bsp/bsp_tree.hpp"
#include "ce_common/async_result.hpp"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <thread>
#include <vector>

void PrintHelp() {
    using std::cout;

    cout << "CE Binary Space Compiler\n";
    cout << "\n";
    cout << "Usage:\n";
    cout << "   ce_bspc <src_map.cemap> <output.cebsp>\n";
}

void PrintProgress(
    const char* label,
    const CE::Common::Progress& progress
) {
    constexpr size_t kBarWidth = 40;

    const size_t completed = progress.GetCompleted();
    const size_t total = progress.GetTotal();
    const float percentage = progress.GetPercentage() * 100.0f;

    const size_t filled = static_cast<size_t>(
        percentage / 100.0f * kBarWidth
    );

    std::cout << '\r' << label << " [";

    for (size_t i = 0; i < kBarWidth; ++i) {
        std::cout << (i < filled ? '#' : '-');
    }

    std::cout << "] "
              << std::fixed << std::setprecision(1)
              << percentage << "% "
              << '(' << completed << '/' << total << ')'
              << std::flush;
}

template<typename T>
CE::Result<T> WaitForTask(
    const char* label,
    CE::Common::AsyncResult<T>& task
) {
    while (!task.IsFinished()) {
        PrintProgress(label, task.GetProgress());
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    PrintProgress(label, task.GetProgress());
    std::cout << '\n';

    return task.Get();
}

int main(const int argc, const char** argv) {
    if (argc < 3) {
        PrintHelp();
        std::cerr << "Not enough arguments.\n";
        return 1;
    }

    if (argc > 3) {
        PrintHelp();
        std::cerr << "Too many arguments.\n";
        return 1;
    }

    const char* input_path = argv[1];
    const char* output_path = argv[2];

    std::cout << "Loading map document from disk\n";

    CE::Common::AsyncResult<CE::BSPC::IO::MapDocument> load_map_doc_task(
        [input_path](CE::Common::Progress& progress) {
            return CE::BSPC::IO::LoadMapDocument(input_path, &progress);
        }
    );

    auto map_doc_parse = WaitForTask(
        "Loading map",
        load_map_doc_task
    );

    if (!map_doc_parse) {
        std::cerr << "Failed to load map:\n";

        for (const CE::Error& error : map_doc_parse.GetErrors()) {
            std::cerr << "  " << error.message
                      << " [" << error.context << "]\n";
        }

        return 1;
    }

    const auto& map_doc = map_doc_parse.Value();

    std::cout << "Structural brushes: "
              << map_doc.structural_brushes.size() << '\n';

    std::cout << "Detail brushes: "
              << map_doc.detail_brushes.size() << '\n';

    // Combine both brush collections. BuildBspTree handles structural
    // construction and detail brush insertion internally.
    std::vector<CE::BSPC::Brush> brushes;
    brushes.reserve(
        map_doc.structural_brushes.size() +
        map_doc.detail_brushes.size()
    );

    brushes.insert(
        brushes.end(),
        map_doc.structural_brushes.begin(),
        map_doc.structural_brushes.end()
    );

    brushes.insert(
        brushes.end(),
        map_doc.detail_brushes.begin(),
        map_doc.detail_brushes.end()
    );

    std::cout << "\nBuilding BSP tree\n";

    CE::Common::AsyncResult<CE::BSPC::BspTree> build_bsp_task(
        [brushes = std::move(brushes)](
            CE::Common::Progress& progress
        ) mutable {
            return CE::BSPC::BuildBspTree(
                std::move(brushes),
                0.01f,
                &progress
            );
        }
    );

    auto bsp_result = WaitForTask(
        "Building BSP",
        build_bsp_task
    );

    if (!bsp_result) {
        std::cerr << "Failed to build BSP tree:\n";

        for (const CE::Error& error : bsp_result.GetErrors()) {
            std::cerr << "  " << error.message
                      << " [" << error.context << "]\n";
        }

        return 1;
    }

    auto& bsp_tree = bsp_result.Value();

    std::cout << "BSP tree built successfully.\n";



    return 0;
}
