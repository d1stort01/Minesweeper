#include <opencv2/opencv.hpp>
#include <opencv2/core/ocl.hpp>
#include <ScreenCapture.hpp>
#include <iostream>

constexpr double scale = 0.4;

int main()
{
    ocl::setUseOpenCL(true);

    ScreenCapture capture;

    if (!capture.Initialize()) {
        std::cout << "Initialize -> false\n";
        return -1;
    }

    String templatePath = "..\\assets\\images\\templ.png";
    Mat templateImg;
    resize(
        imread(templatePath, IMREAD_GRAYSCALE),
        templateImg,
        Size(), scale, scale, INTER_NEAREST);

    namedWindow("Screen Capture", cv::WINDOW_KEEPRATIO);
    //resizeWindow("Screen Capture", 800, 600);

    Mat screen;
    resize(
        capture.GetScreen(),
        screen,
        Size(), scale, scale, INTER_NEAREST);

    Mat gray;
    cvtColor(screen, gray, COLOR_BGR2GRAY);

    Mat result;
    matchTemplate(gray, templateImg, result, TM_CCOEFF_NORMED);

    double minVal, maxVal;
    Point minLoc, maxLoc;
    minMaxLoc(result, &minVal, &maxVal, &minLoc, &maxLoc);
    Point topLeft = maxLoc;
    if (maxVal > 0.8)
        rectangle(screen, topLeft,
            Point(topLeft.x + templateImg.cols, topLeft.y + templateImg.rows),
            Scalar(0, 0, 255), 2);

    while (true)
    {
        auto frame_start = std::chrono::high_resolution_clock::now();

        Mat screen;
        resize(
            capture.GetScreen(),
            screen,
            Size(), scale, scale, INTER_NEAREST);

        auto frame_end = std::chrono::high_resolution_clock::now();
        auto frame_duration = std::chrono::duration_cast<std::chrono::milliseconds>(frame_end - frame_start);
        std::string frame_text = "Latency: " + std::to_string(frame_duration.count()) + " ms";
        putText(screen, frame_text, Point(10, 30), FONT_HERSHEY_SIMPLEX, 1.0, Scalar(0, 255, 0), 2);


        if (screen.empty()) {
            std::cerr << "Image not found\n";
            return -1;
        }

        imshow("Screen Capture", screen);
        waitKey(frame_duration.count());
    }
    return 0;
}