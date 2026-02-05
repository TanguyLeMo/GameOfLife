#ifndef GAMEOFLIFE_GPUHANDLER_H
#define GAMEOFLIFE_GPUHANDLER_H
#include <cstdint>
#include <vector>


class GpuHandler
{
public:
    GpuHandler(std::uint32_t inner_rows,std::uint32_t inner_cols);
    ~GpuHandler();
    void calculate_snipped(std::vector<unsigned char> &out, const std::vector<unsigned char> &board_snipped) const;
private:
    std::uint32_t snipped_rows;
    std::uint32_t snipped_cols;
    //Keeps additional 2 rows to keep track of its borders (left,right / top,bottom)
    std::uint32_t total_snipped_rows;
    std::uint32_t total_snipped_cols;

    std::uint32_t board_size;
    std::uint32_t out_size;

    unsigned char* gpu_board_snipped;
    unsigned char* gpu_out;
};


#endif //GAMEOFLIFE_GPUHANDLER_H