// Rendering snapshot tests: every sample screen (test/support/scenes.h) must
// match its reference image in test/snapshots/ pixel for pixel.
//
// After an intentional UI change, run tools/update_snapshots.sh to re-record
// the references (and look at tools/render_previews.sh output first). On a
// mismatch the rendered image is written next to the reference as
// <name>.actual.pbm for comparison.
#include <unity.h>

#include <cstdlib>
#include <string>

#include "../support/pbm.h"
#include "../support/scenes.h"

void setUp() {}
void tearDown() {}

namespace {

bool updateRequested() {
    const char* flag = std::getenv("UPDATE_SNAPSHOTS");
    return flag != nullptr && std::string(flag) == "1";
}

int countDifferentPixels(const ui::Canvas& a, const ui::Canvas& b) {
    int diff = 0;
    for (int y = 0; y < a.height(); ++y) {
        for (int x = 0; x < a.width(); ++x) {
            diff += a.pixel(x, y) != b.pixel(x, y);
        }
    }
    return diff;
}

void checkScene(const scenes::Scene& scene) {
    const std::string reference = std::string(SNAPSHOT_DIR) + "/" + scene.name + ".pbm";
    if (updateRequested()) {
        TEST_ASSERT_TRUE_MESSAGE(writePbm(scene.canvas, reference), reference.c_str());
        return;
    }
    ui::Canvas expected(1, 1);
    const std::string missing =
        "missing snapshot " + reference + " (run tools/update_snapshots.sh to create it)";
    TEST_ASSERT_TRUE_MESSAGE(readPbm(reference, expected), missing.c_str());
    TEST_ASSERT_EQUAL_MESSAGE(expected.width(), scene.canvas.width(), scene.name.c_str());
    TEST_ASSERT_EQUAL_MESSAGE(expected.height(), scene.canvas.height(), scene.name.c_str());
    if (!(expected == scene.canvas)) {
        const std::string actual = std::string(SNAPSHOT_DIR) + "/" + scene.name + ".actual.pbm";
        writePbm(scene.canvas, actual);
        const std::string message = scene.name + ": " +
                                    std::to_string(countDifferentPixels(expected, scene.canvas)) +
                                    " pixels differ, see " + actual;
        TEST_FAIL_MESSAGE(message.c_str());
    }
}

}  // namespace

static void test_all_scenes_match_snapshots() {
    const auto all = scenes::allScenes();
    TEST_ASSERT_TRUE(all.size() >= 12);
    for (const scenes::Scene& scene : all) {
        checkScene(scene);
    }
}

static void test_rendering_is_deterministic() {
    const auto first = scenes::allScenes();
    const auto second = scenes::allScenes();
    for (std::size_t i = 0; i < first.size(); ++i) {
        TEST_ASSERT_TRUE_MESSAGE(first[i].canvas == second[i].canvas, first[i].name.c_str());
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_all_scenes_match_snapshots);
    RUN_TEST(test_rendering_is_deterministic);
    return UNITY_END();
}
