// Portable deterministic regression dump. Build separately against each branch.
#include "../demo_engine.hpp"
#include <iomanip>

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Usage: regression ASSET_DIR OUTPUT_PREFIX original|anniversary\n";
        return 1;
    }
    DemoEngine engine(argv[1]);
    engine.reset(std::string(argv[3]) == "anniversary");
    std::ofstream audio(std::string(argv[2]) + ".pcm", std::ios::binary);
    std::ofstream video(std::string(argv[2]) + ".frames", std::ios::binary);
    if (!audio || !video) return 2;
    std::array<int16_t, 2048> pcm{};
    while (auto frames = engine.renderAudio(pcm.data(), pcm.size()/2)) {
        audio.write(reinterpret_cast<const char*>(pcm.data()), frames*2*sizeof(int16_t));
    }
    // Sample visual output every second using the portable renderer.
    std::array<uint32_t, 128000> pixels{};
    for (size_t sample = 0; sample < engine.durationFrames(); sample += 48000) {
        int height = 0;
        engine.renderVideo(sample, pixels, height);
        video.write(reinterpret_cast<const char*>(&height), sizeof(height));
        video.write(reinterpret_cast<const char*>(pixels.data()), 320*height*sizeof(uint32_t));
    }
    return audio && video ? 0 : 3;
}
