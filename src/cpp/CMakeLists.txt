cmake_minimum_required(VERSION 3.20)
project(campus_area_mc CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/W4 /utf-8)
endif()

# 영상, 영역, 난수, 추정기: 모든 실행 파일이 같이 쓰는 핵심 코드
add_library(areacore STATIC raster.cpp region.cpp point_source.cpp estimators.cpp shapes.cpp stats.cpp)
target_include_directories(areacore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(selftest apps/selftest.cpp)
target_link_libraries(selftest PRIVATE areacore)

# 강의 배포 bmpNew.h 의 주석이 CP949 로 저장돼 있어 /utf-8 에서 C4828 경고가 난다. 원본은 고치지 않고 경고만 끈다.
set_source_files_properties(raster.cpp PROPERTIES COMPILE_OPTIONS "/wd4828")

add_executable(experiments apps/experiments.cpp apps/exp_q1_convergence.cpp apps/exp_q2_methods.cpp apps/exp_q3_pitfalls.cpp
  apps/exp_q4_variance.cpp apps/exp_q5_real_area.cpp)
target_link_libraries(experiments PRIVATE areacore)

add_executable(campus_area apps/campus_area.cpp)
target_link_libraries(campus_area PRIVATE areacore)
