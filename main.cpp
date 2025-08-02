// #define WIN32_LEAN_AND_MEAN //windows specific headers cannot be included in docker
// #include <winsock2.h>
// #include <windows.h>
#include <filesystem>


#include <opencv4/opencv2/opencv.hpp>
#include <opencv4/opencv2/core/utils/logger.hpp>
#include <iostream>
#include <chrono>
#include <thread>
#include <string>

//Imports to convert this codebase into a RESTful API
#include <crow.h>
#include <crow/websocket.h>


//S3
#include <aws/core/Aws.h>
#include <aws/s3/S3Client.h>
#include <aws/s3/model/GetObjectRequest.h>
#include <fstream>

using namespace std;
using namespace cv;
using namespace crow;

//Function to download from S3
bool downloadFromS3(const string& bucketName, const string& objectKey, const string& localFilename){
    Aws::Client::ClientConfiguration config;
    config.region = "ap-southeast-1";
    // config.endpointOverride = "http://localhost:4566" //for local stack testing

    Aws::S3::S3Client s3_client(config);

    Aws::S3::Model::GetObjectRequest object_request;

    object_request.SetBucket(bucketName);
    object_request.SetKey(objectKey);

    auto get_object_outcome = s3_client.GetObject(object_request);

    if(get_object_outcome.IsSuccess()){ //SUCCESSFUL
        auto& retrieved_file = get_object_outcome.GetResultWithOwnership().GetBody();
        ofstream output_file(localFilename, std::ios::binary);
        output_file << retrieved_file.rdbuf();
        cout << "File Has been downloaded from S3 Bucket Successfully, to: " << localFilename <<endl;
        return true; 
    } else{
        cerr << "Failed to download from S3"<< get_object_outcome.GetError().GetMessage() << endl;
        return false;
    }
}



string pixelTOASCII(int pixel_intensity){

    // const string ASCII_CHARS = "@%#*+=. ";
    // const string ASCII_CHARS = " ._-=+*!&#%@";
    const string ASCII_CHARS = "._-=+*!&#%@";
    int index = pixel_intensity * ASCII_CHARS.length() / 256;
    index = max(0, min(index, (int)ASCII_CHARS.length()-1));

    string s = string(1, ASCII_CHARS[index]);

    return s;
}



string convertVideoFrameToAscii(VideoCapture capture, Mat frame, Mat greyscale_frame, Mat resized_frame, int width, int height){
    string ascii_frame;
    capture >> frame; //load the analyses from capture into our 2d array frame
    if(frame.empty()){
        return "error";
    }

    //Turn the mat array to greyscale pixel values, allowing for easy mapping to respective chosen ASCII values later on.
    cvtColor(frame, greyscale_frame, cv::COLOR_BGR2GRAY);

    //Resize the newly initialised greyscale_frame to fit out specified width and height variables.
    resize(greyscale_frame, resized_frame, Size(width, height), 0, 0, INTER_LINEAR);
    for(int i = 0; i < height; i++){
        for(int j = 0; j < width; j++){
            ascii_frame += pixelTOASCII(resized_frame.at<uchar>(i, j));
        }
        ascii_frame += "\n";
    }

    //Windows specific code, cannot work in linux based image environment through Docker.
    // // Fast Windows console update
    // SetConsoleCursorPosition(hConsole, {0, 0});
    // cout << ascii_frame;
    // cout.flush();  // Force immediate output

    return ascii_frame;
}


int videoToASCII(VideoCapture capture, crow::websocket::connection& connection){
    cv::utils::logging::setLogLevel(cv::utils::logging::LOG_LEVEL_SILENT); //still specified cv namespace although already declared above, for clarity.

    cout << "Hello!!" << endl;

    // //Local usage
    // // string videoPath = "C:\\Users\\thnga\\Desktop\\video_ASCII\\build\\Debug\\test8.mp4";
    // string videoPath = "C:\\Users\\thnga\\Desktop\\video_ASCII\\videos\\localtests\\test8.mp4";
    // VideoCapture capture(videoPath);

    if (!capture.isOpened()) {
        cerr << "Error: Could not open video file!" << endl;
        return -1;
    }

    double videoFPS = capture.get(CAP_PROP_FPS);
    cout << "FPS:"<< videoFPS << endl;

    //Windows specific syntax and functions...cannot work in docker
    // HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    // CONSOLE_CURSOR_INFO cursorInfo;
    // GetConsoleCursorInfo(hConsole, &cursorInfo);
    // cursorInfo.bVisible = FALSE;  // Hide cursor
    // SetConsoleCursorInfo(hConsole, &cursorInfo);

    //Using this:
    cout << "<\033[?25l]"; //ANSI escape code to hide the cursor
    cout << "\033[H]"; //ANSI code to move cursor to top left


    int frame_duration_ms = 1000/videoFPS;

    int width = 150;
    int height = 50;

    int frame_width = capture.get(CAP_PROP_FRAME_WIDTH);
    int frame_height = capture.get(CAP_PROP_FRAME_HEIGHT);

    height = (width * frame_height / frame_width) * 0.4194;

    Mat frame; //specify the dynamic 2d vector array that will store the pixel information for each frame.
    Mat greyscale_frame;
    Mat resized_frame;

    while (true){
        string ascii_frame_result = convertVideoFrameToAscii(capture, frame, greyscale_frame, resized_frame, width, height);
        if(ascii_frame_result == "error"){
            connection.send_text("Error parsing a frame");
            return -1;
        }
        cout << "\033[H]" << ascii_frame_result << flush; //linux based code, ANSI escape character
        connection.send_text(ascii_frame_result);


        // Accurate frame timing
        static auto prev_time = chrono::steady_clock::now();
        auto now = chrono::steady_clock::now();
        auto elapsed = chrono::duration_cast<chrono::milliseconds>(now - prev_time).count();
        int delay = max(1, frame_duration_ms - (int)elapsed);
        this_thread::sleep_for(chrono::milliseconds(delay));
        prev_time = now;
    }
    cout << "\033[?25h"; // restore cursor visibility
    return 0;
}


int main(){
    // videoToASCII();
    cout<<"Hello world"<<endl;
    SimpleApp app;
    // app.loglevel(crow::LogLevel::Warning);
    cv::utils::logging::setLogLevel(cv::utils::logging::LOG_LEVEL_SILENT); //still specified cv namespace although already declared above, for clarity.
    Aws::SDKOptions options;
    Aws::InitAPI(options);

    CROW_WEBSOCKET_ROUTE(app, "/convert")
    .onaccept([&](const crow::request& req, void** userdata){
        CROW_LOG_INFO << "Accepting the connection" << req.remote_ip_address;
        return true;
    })
    .onopen([&](crow::websocket::connection& connection){
        CROW_LOG_INFO << "Websocket connection opened";
    })
    .onmessage([&](crow::websocket::connection& connection, const std::string& data, bool bis_binary){
        auto body = crow::json::load(data);
        if(!body || !body.has("key") || !body.has("bucketName")){
            connection.send_text("Missing parameters");
            connection.close();
            return;
        }

        string key = body["key"].s();
        string bucketName = body["bucketName"].s();
        string localPath = "upload.mp4";

        if(!downloadFromS3(bucketName,key,localPath)){
            connection.send_text("Failed to download file");
            connection.close();
            return;
        }

        VideoCapture capture(localPath);
        if(!capture.isOpened()){
            connection.send_text("Could not open and parse the video");
            connection.close();
            return;
        }

        if(videoToASCII(capture, connection) == -1){
            connection.send_text("Error in parsing video to ASCII");
            connection.close();
        }

        //Else...
        connection.send_text("Done!");
        connection.close();
        capture.release();
        std::filesystem::remove(localPath);

    })
    .onclose([&](crow::websocket::connection& connection, const string& closing_reason, uint16_t with_status_code){
        CROW_LOG_INFO << "Websocket error occured" << with_status_code;
    });
    app.port(18080).multithreaded().run();
    Aws::ShutdownAPI(options);
    return 0;
}