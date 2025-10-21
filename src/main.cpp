#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

struct Args {
    std::string in_path;
    std::string out_path;
    float y_min_db = -130.0f;
    float y_max_db =  -60.0f;
    int   height   = 2048;   // vertical bins
    int   width    = 2048;   // FFT size
};

static void usage() {
    std::cerr <<
      "Usage:\n"
      "  persistence <input_file.fft> <output_file.hist> [y_min] [y_max] [height]\n"
      "Defaults: y_min=-130, y_max=-60, height=2048\n";
}

static bool parse_args(int argc, char** argv, Args& a) {
    if (argc < 3) { usage(); return false; }
    a.in_path  = argv[1];
    a.out_path = argv[2];
    if (argc >= 4) a.y_min_db = std::stof(argv[3]);
    if (argc >= 5) a.y_max_db = std::stof(argv[4]);
    if (argc >= 6) a.height   = std::stoi(argv[5]);
    if (!(a.y_max_db > a.y_min_db) || a.height <= 0) {
        std::cerr << "Error: invalid y range or height.\n"; return false;
    }
    return true;
}

int main(int argc, char** argv) {
    Args args;
    if (!parse_args(argc, argv, args)) return 1;

    const int   WIDTH  = args.width;
    const int   HEIGHT = args.height;
    const float YMIN   = args.y_min_db;
    const float YMAX   = args.y_max_db;
    const float bin_size = (YMAX - YMIN) / static_cast<float>(HEIGHT);

    std::ifstream fin(args.in_path, std::ios::binary);
    if (!fin) { std::cerr << "Error: cannot open input.\n"; return 1; }

    fin.seekg(0, std::ios::end);
    std::streampos fsize = fin.tellg();
    fin.seekg(0, std::ios::beg);

    const std::size_t bytes_per_frame = static_cast<std::size_t>(WIDTH) * sizeof(float);
    if (fsize <= 0 || static_cast<std::size_t>(fsize) % bytes_per_frame != 0) {
        std::cerr << "Error: input size not multiple of 2048 float32.\n"; return 1;
    }
    const std::size_t n_frames = static_cast<std::size_t>(fsize) / bytes_per_frame;

    std::vector<uint32_t> hist(static_cast<std::size_t>(HEIGHT) * WIDTH, 0);
    std::vector<float>    frame(WIDTH);

    for (std::size_t f = 0; f < n_frames; ++f) {
        if (!fin.read(reinterpret_cast<char*>(frame.data()), bytes_per_frame)) {
            std::cerr << "Error: short read.\n"; return 1;
        }
        for (int x = 0; x < WIDTH; ++x) {
            float db = frame[x];                 // input already in dB
            if (db < YMIN || db > YMAX) continue;
            float t = (db - YMIN) / bin_size;    // [0, HEIGHT]
            int y = static_cast<int>(std::floor(t));
            if (y < 0) y = 0;
            if (y >= HEIGHT) y = HEIGHT - 1;
            hist[static_cast<std::size_t>(y) * WIDTH + static_cast<std::size_t>(x)] += 1;
        }
    }
    fin.close();

    std::ofstream fout(args.out_path, std::ios::binary);
    if (!fout) { std::cerr << "Error: cannot open output.\n"; return 1; }
    fout.write(reinterpret_cast<const char*>(hist.data()),
               static_cast<std::streamsize>(hist.size() * sizeof(uint32_t)));
    if (!fout) { std::cerr << "Error: write failed.\n"; return 1; }
    fout.close();

    std::cout << "Wrote " << args.out_path << " (" << WIDTH << "x" << HEIGHT << ")\n";
    return 0;
}
