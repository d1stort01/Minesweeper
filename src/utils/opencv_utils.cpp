#include <utils/opencv_utils.hpp>
#include <opencv2/core/ocl.hpp>

Point GetWinPoint(ScreenCapture& capture) {
    ocl::setUseOpenCL(true);
    Mat map_img = imread("..\\assets\\images\\templ.png", IMREAD_GRAYSCALE);
    Mat screen = capture.GetScreen();
    Mat gray;
    cvtColor(screen, gray, COLOR_BGR2GRAY);
    Mat result;
    matchTemplate(gray, map_img, result, TM_CCOEFF_NORMED);

    double min_val, max_val;
    Point min_loc(0, 0), max_loc(0, 0);
    minMaxLoc(result, &min_val, &max_val, &min_loc, &max_loc);

    return max_loc;
}

void ScreenFlag(int x, int y, int win_offset_x, int win_offset_y)
{
    int cx = win_offset_x + x + GRID_SIZE / 2;
    int cy = win_offset_y + y + GRID_SIZE / 2;

    SetCursorPos(cx, cy);
    mouse_event(MOUSEEVENTF_RIGHTDOWN, 0, 0, 0, 0);
    mouse_event(MOUSEEVENTF_RIGHTUP, 0, 0, 0, 0);
    //Sleep(100);
}

void ScreenClick(int x, int y, int win_offset_x, int win_offset_y)
{
    int cx = win_offset_x + x + GRID_SIZE / 2;
    int cy = win_offset_y + y + GRID_SIZE / 2;

    SetCursorPos(cx, cy);
    mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
    mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
    //Sleep(100);
}
