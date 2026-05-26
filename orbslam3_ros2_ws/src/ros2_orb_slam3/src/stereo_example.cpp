#include <memory>
#include <string>
#include <iostream>
#include <thread>
#include <chrono>
#include <algorithm>
#include <fstream>
#include <filesystem>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/image.hpp"
#include "cv_bridge/cv_bridge.h"
#include "message_filters/subscriber.h"
#include "message_filters/synchronizer.h"
#include "message_filters/sync_policies/approximate_time.h"
#include <opencv2/opencv.hpp>
#include "System.h"

class StereoSlamNode : public rclcpp::Node
{
public:
    StereoSlamNode() : Node("orb_slam3_stereo_node")
    {
        this->declare_parameter<std::string>("voc_file", "");
        this->declare_parameter<std::string>("settings_file", "");
        this->declare_parameter<std::string>("left_topic", "/left/image_raw");
        this->declare_parameter<std::string>("right_topic", "/right/image_raw");
        this->declare_parameter<bool>("use_viewer", false);
        this->declare_parameter<bool>("use_dataset", false);
        this->declare_parameter<std::string>("dataset_left_dir", "");
        this->declare_parameter<std::string>("dataset_right_dir", "");
        this->declare_parameter<std::string>("dataset_timestamps", "");

        voc_file_ = this->get_parameter("voc_file").as_string();
        settings_file_ = this->get_parameter("settings_file").as_string();
        left_topic_ = this->get_parameter("left_topic").as_string();
        right_topic_ = this->get_parameter("right_topic").as_string();
        use_viewer_ = this->get_parameter("use_viewer").as_bool();
        bool use_dataset = this->get_parameter("use_dataset").as_bool();

        if (voc_file_.empty()) {
            RCLCPP_FATAL(this->get_logger(), "Parameter voc_file is empty");
            throw std::runtime_error("voc_file is empty");
        }

        RCLCPP_INFO(this->get_logger(), "Vocabulary: %s", voc_file_.c_str());

        slam_ = std::make_shared<ORB_SLAM3::System>(
            voc_file_, settings_file_, ORB_SLAM3::System::STEREO, use_viewer_);

        if (use_dataset) {
            RCLCPP_INFO(this->get_logger(), "Mode: Dataset reader");
            std::string left_dir = this->get_parameter("dataset_left_dir").as_string();
            std::string right_dir = this->get_parameter("dataset_right_dir").as_string();
            std::string ts_file = this->get_parameter("dataset_timestamps").as_string();
            runFromDataset(left_dir, right_dir, ts_file);
        } else {
            RCLCPP_INFO(this->get_logger(), "Mode: ROS2 topics");
            left_sub_.subscribe(this, left_topic_);
            right_sub_.subscribe(this, right_topic_);
            sync_ = std::make_shared<Synchronizer>(SyncPolicy(10), left_sub_, right_sub_);
            sync_->registerCallback(std::bind(&StereoSlamNode::stereoCallback, this,
                std::placeholders::_1, std::placeholders::_2));
        }
    }

    ~StereoSlamNode() {
        if (slam_) slam_->Shutdown();
    }

private:
    using ImageMsg = sensor_msgs::msg::Image;
    using SyncPolicy = message_filters::sync_policies::ApproximateTime<ImageMsg, ImageMsg>;
    using Synchronizer = message_filters::Synchronizer<SyncPolicy>;

    void stereoCallback(const ImageMsg::ConstSharedPtr& left_msg,
                        const ImageMsg::ConstSharedPtr& right_msg)
    {
        cv_bridge::CvImageConstPtr left_cv, right_cv;
        try {
            left_cv = cv_bridge::toCvShare(left_msg, "bgr8");
            right_cv = cv_bridge::toCvShare(right_msg, "bgr8");
        } catch (...) { return; }

        double ts = left_msg->header.stamp.sec + left_msg->header.stamp.nanosec * 1e-9;
        slam_->TrackStereo(left_cv->image, right_cv->image, ts);
    }

    void runFromDataset(const std::string& left_dir, const std::string& right_dir,
                        const std::string& timestamps_file)
    {
        std::vector<std::string> left_files, right_files;
        for (const auto& e : std::filesystem::directory_iterator(left_dir))
            if (e.path().extension() == ".png" || e.path().extension() == ".jpg")
                left_files.push_back(e.path().filename().string());
        for (const auto& e : std::filesystem::directory_iterator(right_dir))
            if (e.path().extension() == ".png" || e.path().extension() == ".jpg")
                right_files.push_back(e.path().filename().string());
        std::sort(left_files.begin(), left_files.end());
        std::sort(right_files.begin(), right_files.end());

        std::vector<double> timestamps;
        if (!timestamps_file.empty() && std::filesystem::exists(timestamps_file)) {
            std::ifstream f(timestamps_file);
            std::string line;
            while (std::getline(f, line)) timestamps.push_back(std::stod(line));
        } else {
            for (size_t i = 0; i < left_files.size(); i++)
                timestamps.push_back(static_cast<double>(i) / 10.0);
        }

        // size_t count = std::min({left_files.size(), right_files.size(), timestamps.size()});
        size_t count = std::min({left_files.size(), right_files.size(), timestamps.size()});
        // Ограничение количества кадров
        count = std::min(count, (size_t)2000);
        RCLCPP_INFO(this->get_logger(), "Processing %zu frames from dataset", count);

        for (size_t i = 0; i < count && rclcpp::ok(); i++) {
            cv::Mat left = cv::imread(left_dir + "/" + left_files[i], cv::IMREAD_COLOR);
            cv::Mat right = cv::imread(right_dir + "/" + right_files[i], cv::IMREAD_COLOR);
            if (left.empty() || right.empty()) continue;

            RCLCPP_INFO(this->get_logger(), "Frame %zu/%zu", i + 1, count);
            slam_->TrackStereo(left, right, timestamps[i]);
            rclcpp::spin_some(this->get_node_base_interface());
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        slam_->SaveTrajectoryTUM("trajectory_tum.txt");
        slam_->SaveKeyFrameTrajectoryTUM("keyframe_trajectory.txt");
        RCLCPP_INFO(this->get_logger(), "Done. Trajectory saved.");
        rclcpp::shutdown();
    }

    std::string voc_file_, settings_file_, left_topic_, right_topic_;
    bool use_viewer_;
    std::shared_ptr<ORB_SLAM3::System> slam_;
    message_filters::Subscriber<ImageMsg> left_sub_, right_sub_;
    std::shared_ptr<Synchronizer> sync_;
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    try {
        auto node = std::make_shared<StereoSlamNode>();
        rclcpp::spin(node);
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
    }
    rclcpp::shutdown();
    return 0;
}