// render_previews — host tool: renders every sample screen (see
// test/support/scenes.h) to PNG so layouts can be reviewed without flashing.
// Build and run with tools/render_previews.sh.
#include <cstdio>
#include <string>

#include "../../test/support/scenes.h"
#include "png_writer.h"

int main(int argc, char** argv) {
    const std::string outDir = argc > 1 ? argv[1] : "previews";
    int failures = 0;
    for (const scenes::Scene& scene : scenes::allScenes()) {
        const std::string path = outDir + "/" + scene.name + ".png";
        if (png::write(scene.canvas, path)) {
            std::printf("wrote %s\n", path.c_str());
        } else {
            std::fprintf(stderr, "failed to write %s\n", path.c_str());
            ++failures;
        }
    }
    return failures == 0 ? 0 : 1;
}
