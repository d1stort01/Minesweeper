#include <opencv2/opencv.hpp>
#include <opencv2/core/ocl.hpp>
#include <ScreenCapture.hpp>
#include <iostream>
#include <utils/opencv_utils.hpp>
#include <vector>
#include <random>
using namespace std;

vector<Mat> nums_img;
Mat map_img;
Mat unknown_img;
Mat flag_img;
Mat blank_img;
Mat boom_img;

Mat screen;

double thresh = 0.9;
const int MAP_SIZE_X = 30;
const int MAP_SIZE_Y = 16;
int win_offset_x;
int win_offset_y;

struct Tile {
    Point pos;
    int type;
    bool checked;
    Tile() :type(UNKNOWN), checked(false) {};
};

Tile tile_map[MAP_SIZE_X][MAP_SIZE_Y];

void ReadImg() {
    map_img = imread("..\\assets\\images\\templ.png", IMREAD_GRAYSCALE);
    unknown_img = imread("..\\assets\\images\\unknown.png", IMREAD_GRAYSCALE);
    flag_img = imread("..\\assets\\images\\flag.png", IMREAD_GRAYSCALE);
    blank_img = imread("..\\assets\\images\\blank.png", IMREAD_GRAYSCALE);
    boom_img = imread("..\\assets\\images\\boom.png", IMREAD_GRAYSCALE);
    if (map_img.empty() || unknown_img.empty() || flag_img.empty()) {
        cout << "empty() -> true\n";
    }
    for (char i = '1'; i <= '8'; i++) {
        string img_path = "..\\assets\\images\\0";
        img_path.append(1, i);
        img_path.append(".png");
        Mat img = imread(img_path, IMREAD_GRAYSCALE);
        if (!img.empty())
            nums_img.push_back(img);
        else
            cout << "empty() -> true\n";
    }
}

int GetType(Point pos) {
    Mat img = screen(Rect(Point(pos.x, pos.y), Point(pos.x + GRID_SIZE, pos.y + GRID_SIZE))).clone();
    Mat gray;
    cvtColor(img, gray, COLOR_BGR2GRAY);
    Mat result;
    matchTemplate(gray, boom_img, result, TM_CCOEFF_NORMED);
    if (result.ptr<float>(0)[0] > 0.9) {
        //cout << result.ptr<float>(0)[0] << " Type: " << "UNKNOWN\n";
        return BOOM;
    }
    matchTemplate(gray, blank_img, result, TM_CCOEFF_NORMED);
    if (result.ptr<float>(0)[0] > 0.9) {
        //cout << result.ptr<float>(0)[0] << " Type: " << "BLANK\n";
        return BLANK;
    }
    for (int i = 0; i < 8; i++) {
        matchTemplate(gray, nums_img[i], result, TM_CCOEFF_NORMED);
        if (result.ptr<float>(0)[0] > 0.9) {
            //cout << result.ptr<float>(0)[0] << " Type: " << i + 1 << "\n";
            return i + 1;
        }
    }
    //cout << result.ptr<float>(0)[0] << " Type: " << -1 << "\n";
    return -1;
}

void InitMap() {
    Mat gray;
    cvtColor(screen, gray, COLOR_BGR2GRAY);
    Mat result;
    matchTemplate(gray, unknown_img, result, TM_CCOEFF_NORMED);
    int map_x = 0, map_y = 0;
    for (int y = 0; y < result.rows; ++y) {
        const float* ptr = result.ptr<float>(y);
        for (int x = 0; x < result.cols; ++x) {
            if (ptr[x] >= thresh) {
                tile_map[map_x][map_y].pos = Point(x, y);
                map_x++;
                if (map_x >= MAP_SIZE_X) {
                    map_y++;
                    map_x = 0;
                }
                if (map_y >= MAP_SIZE_Y) {
                    break;
                }
            }
        }
    }
}

void PrintMap() {
    for (int j = 0; j < MAP_SIZE_Y; j++) {
        for (int i = 0; i < MAP_SIZE_X; i++) {
            switch (tile_map[i][j].type) {
            case UNKNOWN:
                cout << '_';
                break;
            case FLAG:
                cout << 'F';
                break;
            case BLANK:
                cout << '#';
                break;
            default:
                cout << tile_map[i][j].type;
                break;
            }
            cout << ' ';
        }
        cout << '\n';
    }
}

void ClearMap() {
    for (int i = 0; i < MAP_SIZE_X; i++) {
        for (int j = 0; j < MAP_SIZE_Y; j++) {
            tile_map[i][j].type = UNKNOWN;
        }
    }
}

int UpdateMap() {
    for (int x = 0; x < MAP_SIZE_X; x++) {
        for (int y = 0; y < MAP_SIZE_Y; y++) {
            if (tile_map[x][y].type == UNKNOWN) {
                int type_ = GetType(tile_map[x][y].pos);
                if (type_ == -1) {
                    continue;
                }
                if (type_ == BOOM) {
                    return -1;
                }
                tile_map[x][y].type = type_;
            }
        }
    }
    return 1;
}

int Flag(int px, int py, int n) {
    vector<pair<int, int>> flag_pos, unknown_pos;
    int dx[8] = { -1,-1,-1,1,1,1,0,0 };
    int dy[8] = { -1,0,1,-1,0,1,-1,1 };
    for (int i = 0; i < 8; i++) {
        int x = px + dx[i];
        int y = py + dy[i];
        if (x < 0 || y < 0 || x >= MAP_SIZE_X || y >= MAP_SIZE_Y) {
            continue;
        }
        if (tile_map[x][y].type == FLAG) {
            flag_pos.emplace_back(x, y);
        }
        if (tile_map[x][y].type == UNKNOWN) {
            unknown_pos.emplace_back(x, y);
        }
    }

    if (flag_pos.size() == n) {
        tile_map[px][py].checked = true;
        for (auto& p : unknown_pos) {
            Point tp = tile_map[p.first][p.second].pos;
            ScreenClick(tp.x, tp.y, win_offset_x, win_offset_y);
            //cout << p.first << ", " << p.second << " clicked.\n";
        }
        return 1;
    }
    else if (flag_pos.size() + unknown_pos.size() == n) {
        tile_map[px][py].checked = true;
        for (auto& p : unknown_pos) {
            Point tp = tile_map[p.first][p.second].pos;
            ScreenFlag(tp.x, tp.y, win_offset_x, win_offset_y);
            tile_map[p.first][p.second].type = FLAG;
            //cout << p.first << ", " << p.second << " flagged.\n";
        }
        return 1;
    }
    return -1;
}

int NextStep() {
    for (int x = 0; x < MAP_SIZE_X; x++) {
        for (int y = 0; y < MAP_SIZE_Y; y++) {
            if (tile_map[x][y].type >= 1 && tile_map[x][y].type <= 8 && !tile_map[x][y].checked) {
                if (Flag(x, y, tile_map[x][y].type) == 1) {
                    return 1;
                }
            }
        }
    }
    return -1;
}

void Restart() {
    ocl::setUseOpenCL(true);
    Mat start = imread("..\\assets\\images\\start.png", IMREAD_GRAYSCALE);
    Mat gray;
    cvtColor(screen, gray, COLOR_BGR2GRAY);
    Mat result;
    matchTemplate(gray, start, result, TM_CCOEFF_NORMED);

    double min_val, max_val;
    Point min_loc(0, 0), max_loc(0, 0);
    minMaxLoc(result, &min_val, &max_val, &min_loc, &max_loc);

    ScreenClick(max_loc.x, max_loc.y, win_offset_x, win_offset_y);
}

static std::mt19937 rng{ std::random_device{}() };

int rand_int(int min, int max) {
    std::uniform_int_distribution<int> dist(min, max - 1);
    return dist(rng);
}

int main()
{
    ScreenCapture capture;
    if (!capture.Initialize()) {
        cout << "Initialize -> false\n";
        return -1;
    }
    ReadImg();
    namedWindow("Screen Capture", cv::WINDOW_KEEPRATIO);
    system("pause");

    Point win_pos = GetWinPoint(capture);
    win_offset_x = win_pos.x;
    win_offset_y = win_pos.y;
    Point tl(win_pos), br(win_pos.x + map_img.cols, win_pos.y + map_img.rows);
    screen = capture.GetScreen()(Rect(tl, br)).clone();
    InitMap();

    int count = 0;
    while (true)
    {
        auto frame_start = chrono::high_resolution_clock::now();
        screen = capture.GetScreen()(Rect(tl, br)).clone();
        if (UpdateMap() == -1) {
            PrintMap();
            cout << "game over" << '\n';
            system("pause");
            ClearMap();
            Restart();
        }
        if (NextStep() == -1) {
            //PrintMap();
            //cout << "can't find out" << '\n';
            //system("pause");
            while (true) {
                int rx = rand_int(0, MAP_SIZE_X);
                int ry = rand_int(0, MAP_SIZE_Y);
                if (tile_map[rx][ry].type == UNKNOWN)
                {
                    Point p = tile_map[rx][ry].pos;
                    ScreenClick(p.x, p.y, win_offset_x, win_offset_y);
                    break;
                }
            }
        }

        auto frame_end = chrono::high_resolution_clock::now();
        auto frame_duration = chrono::duration_cast<chrono::milliseconds>(frame_end - frame_start);
        string frame_text = "Latency: " + to_string(frame_duration.count()) + " ms";
        //cout << frame_text << '\n';
        //putText(screen, frame_text, Point(10, 30), FONT_HERSHEY_SIMPLEX, 1.0, Scalar(0, 255, 0), 2);

        //if (screen.empty()) {
        //    cerr << "Image not found\n";
        //    return -1;
        //}

        //imshow("Screen Capture", screen);
        //int key = waitKey(1);
        //if (key == 'q') {
        //    break;
        //}
    }

    PrintMap();




    //Point p = tile_map[3][7].pos;
    //ScreenFlag(p.x, p.y, win_pos.x, win_pos.y);
    //Sleep(1000);

    //screen = capture.GetScreen()(Rect(tl, br)).clone();
    //rectangle(screen, Point(p.x, p.y), Point(p.x + GRID_SIZE, p.y + GRID_SIZE), cv::Scalar(0, 0, 255), 1);

    //imshow("Screen Capture", screen);
    //waitKey();
    //screen = capture.GetScreen()(Rect(tl, br)).clone();

    //int type_ = GetType(p);
    //UpdateMap();
    system("pause");
    return 0;
}