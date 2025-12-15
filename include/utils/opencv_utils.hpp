#pragma once
#include <opencv2/opencv.hpp>
#include <ScreenCapture.hpp>

const int UNKNOWN = 0;
const int FLAG = 9;
const int BLANK = 10;
const int BOOM = 11;
constexpr double scale = 0.4;
const int GRID_SIZE = 28;

Point GetWinPoint(ScreenCapture& capture);

void ScreenFlag(int x, int y, int win_offset_x, int win_offset_y);
void ScreenClick(int x, int y, int win_offset_x, int win_offset_y);
