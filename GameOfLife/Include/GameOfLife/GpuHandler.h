#ifndef GAMEOFLIFE_GPUHANDLER_H
#define GAMEOFLIFE_GPUHANDLER_H
#include <cstdint>
#include <vector>


class GpuHandler
{
public:
    GpuHandler(std::uint32_t rows,std::uint32_t cols);
    ~GpuHandler();
    void calculate_snipped(std::vector<unsigned char> &out, const std::vector<unsigned char> &board_snipped, uint32_t rows,  uint32_t cols) const;
private:
    unsigned char* gpu_board_snipped;
    unsigned char* gpu_out;
    std::uint32_t snip_rows;
    std::uint32_t snip_cols;
};


#endif //GAMEOFLIFE_GPUHANDLER_H