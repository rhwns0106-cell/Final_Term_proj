// experiments : 질문별 실험을 돌려 결과 CSV 를 만든다.
//
// 사용법: experiments <data 폴더> <출력 폴더> [q1|q2|q3|q4|q5|all]
#include <cstdio>
#include <string>

#include "exp_common.h"

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: experiments <data_dir> <out_dir> [q1|q2|q3|q4|q5|all]\n");
        return 2;
    }
    const experiment::Paths paths{argv[1], argv[2]};
    const std::string which = (argc > 3) ? argv[3] : "all";
    if (which == "q1" || which == "all") experiment::run_q1_convergence(paths);
    if (which == "q2" || which == "all") experiment::run_q2_methods(paths);
    if (which == "q3" || which == "all") experiment::run_q3_pitfalls(paths);
    if (which == "q4" || which == "all") experiment::run_q4_variance(paths);
    if (which == "q5" || which == "all") experiment::run_q5_real_area(paths);
    return 0;
}
