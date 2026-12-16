#include "ce_bspc/io/map_document.hpp"
#include "ce_bspc/bsp/bsp_tree.hpp"
#include "ce_bspc/bsp/portal.hpp"
#include "ce_bspc/bsp/vis.hpp"
#include "ce_bspc/global.hpp"
#include "ce_bspc/bsp/mesh.hpp"
#include "ce_bspc/io/cebsp.hpp"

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

    if (bsp_tree.stats.split_failures != 0 ||
        bsp_tree.stats.on_plane_duplicates != 0) {
        std::cout << "Warning: " << bsp_tree.stats.split_failures
                  << " split failures, " << bsp_tree.stats.on_plane_duplicates
                  << " on-plane duplicates. The leak check may miss leaks.\n";
    }

    std::cout << "\nBuilding portals\n";

    CE::Common::AsyncResult<CE::BSPC::PortalGraph> build_portals_task(
        [&bsp_tree](CE::Common::Progress& progress) {
            return CE::BSPC::BuildPortalGraph(
                bsp_tree,
                CE::BSPC::Global::gWorldBounds,
                0.01f,
                &progress
            );
        }
    );

    auto portal_result = WaitForTask(
        "Building portals",
        build_portals_task
    );

    if (!portal_result) {
        std::cerr << "Failed to build portal graph:\n";

        for (const CE::Error& error : portal_result.GetErrors()) {
            std::cerr << "  " << error.message
                    << " [" << error.context << "]\n";
        }

        return 1;
    }

    auto& portal_graph = portal_result.Value();

    std::cout << "Portal graph built successfully.\n";
    std::cout << "Portals: " << portal_graph.portals.size() << '\n';

    size_t solid_leaves = 0;
    size_t outside_reachable = 0;

    for (size_t i = 0; i < portal_graph.connectivity.solid.size(); ++i) {
        solid_leaves += portal_graph.connectivity.solid[i] != 0;
        outside_reachable +=
            portal_graph.connectivity.outside_reachable[i] != 0;
    }

    std::cout << "Solid leaves: " << solid_leaves << '\n';
    std::cout << "Outside reachable leaves: "
            << outside_reachable << '\n';


    std::cout << "\nBuilding visibility\n";

    CE::BSPC::VisOptions vis_options;
    vis_options.fast = false;
    vis_options.threads = 0;
    vis_options.max_steps_per_portal = 100'000;
    vis_options.epsilon = 0.01f;

    CE::Common::AsyncResult<CE::BSPC::VisData> build_vis_task(
        [&bsp_tree, &portal_graph, vis_options](
            CE::Common::Progress& progress
        ) {
            return CE::BSPC::BuildVis(
                bsp_tree,
                portal_graph,
                vis_options,
                &progress
            );
        }
    );

    auto vis_result = WaitForTask(
        "Building VIS",
        build_vis_task
    );

    if (!vis_result) {
        std::cerr << "Failed to build visibility:\n";

        for (const CE::Error& error : vis_result.GetErrors()) {
            std::cerr << "  " << error.message
                      << " [" << error.context << "]\n";
        }

        return 1;
    }

    auto& vis_data = vis_result.Value();

    std::cout << "Visibility built successfully.\n";
    std::cout << "Clusters: " << vis_data.cluster_count << '\n';
    std::cout << "Fallback portals: "
              << vis_data.fallback_portals << '\n';

    std::cout << "\nBuilding mesh\n";

    CE::Common::AsyncResult<CE::BSPC::BspMesh> mesh_task(
        [&bsp_tree](CE::Common::Progress& progress) {
            return CE::BSPC::BuildBspMesh(bsp_tree, {}, &progress);
        }
    );

    auto mesh_result = WaitForTask("Building mesh", mesh_task);

    if (!mesh_result) {
        std::cerr << "Failed to build mesh:\n";
        for (const CE::Error& error : mesh_result.GetErrors()) {
            std::cerr << "  " << error.message << " [" << error.context << "]\n";
        }
        return 1;
    }

    const auto& mesh = mesh_result.Value();
    const auto& s = mesh.stats;

    std::cout << "Faces: " << s.faces_generated << " generated, "
            << s.faces_deduped << " deduped, "
            << s.faces_culled_buried << " buried, "
            << s.faces_merged << " merges, "
            << s.faces_final << " final\n"
            << "T-junction vertices added: " << s.tjunction_vertices_added << '\n'
            << "Vertices: " << mesh.vertices.size() << '\n';

    auto bytes = CE::BSPC::IO::SerializeCeBsp(
        bsp_tree, mesh, vis_data, CE::BSPC::Global::gWorldBounds
    );

    if (!bytes) {
        std::cerr << "Failed to serialize map:\n";
        for (const CE::Error& error : bytes.GetErrors()) {
            std::cerr << "  " << error.message << " [" << error.context << "]\n";
        }
        return 1;
    }

    auto written = CE::BSPC::IO::WriteCeBspFile(output_path, bytes.Value());

    if (!written) {
        std::cerr << "Failed to write output:\n";
        for (const CE::Error& error : written.GetErrors()) {
            std::cerr << "  " << error.message << " [" << error.context << "]\n";
        }
        return 1;
    }

    std::cout << "Wrote " << written.Value() << " bytes to " << output_path << '\n';
    return 0;
}
