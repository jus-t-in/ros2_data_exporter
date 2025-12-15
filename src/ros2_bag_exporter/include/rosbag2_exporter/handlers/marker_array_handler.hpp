/*
 * Author: Abdalrahman M. Amer, www.linkedin.com/in/abdalrahman-m-amer (Template)
 * Adapted for MarkerArray support
 * Date: 15.12.2024
 * Description: Handler for exporting visualization_msgs/msg/MarkerArray messages to CSV files.
 */

#ifndef ROSBAG2_EXPORTER__HANDLERS__MARKER_ARRAY_HANDLER_HPP_
#define ROSBAG2_EXPORTER__HANDLERS__MARKER_ARRAY_HANDLER_HPP_

#include "rosbag2_exporter/handlers/base_handler.hpp"
#include <visualization_msgs/msg/marker_array.hpp>
#include <visualization_msgs/msg/marker.hpp>
#include <rclcpp/serialization.hpp>
#include <rclcpp/serialized_message.hpp>
#include <rclcpp/logger.hpp>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <filesystem>
#include <vector>

namespace rosbag2_exporter
{

class MarkerArrayHandler : public BaseHandler
{
public:
  // Constructor to accept logger
  MarkerArrayHandler(const std::string & topic_dir, rclcpp::Logger logger)
  : BaseHandler(logger), topic_dir_(topic_dir)
  {}

  // Override the process_message function for MarkerArray messages
  void process_message(const rclcpp::SerializedMessage & serialized_msg,
                      const std::string & topic,
                      size_t index) override
  {
    // 1. Deserialize the incoming message
    visualization_msgs::msg::MarkerArray marker_array_data;
    rclcpp::Serialization<visualization_msgs::msg::MarkerArray> serializer;
    serializer.deserialize_message(&serialized_msg, &marker_array_data);

    // 2. Create a timestamp string from the current index (MarkerArray doesn't have header)
    // Use first marker's header if available
    std::string timestamp;
    if (!marker_array_data.markers.empty() && marker_array_data.markers[0].header.stamp.sec != 0) {
      std::stringstream ss_timestamp;
      ss_timestamp << marker_array_data.markers[0].header.stamp.sec << "-"
                   << std::setw(9) << std::setfill('0') << marker_array_data.markers[0].header.stamp.nanosec;
      timestamp = ss_timestamp.str();
    } else {
      // Fallback to index-based naming
      std::stringstream ss_index;
      ss_index << std::setw(6) << std::setfill('0') << index;
      timestamp = ss_index.str();
    }

    // 3. Sanitize the topic name (remove leading '/')
    std::string sanitized_topic = topic;
    if (!sanitized_topic.empty() && sanitized_topic[0] == '/') {
      sanitized_topic = sanitized_topic.substr(1);
    }

    // 4. Construct the directory path based on the topic
    std::filesystem::path dir_path = topic_dir_;

    // 5. Ensure the directory exists, create if necessary
    if (!std::filesystem::exists(dir_path)) {
      RCLCPP_INFO(logger_, "Creating directory: %s", dir_path.c_str());
      try {
        std::filesystem::create_directories(dir_path);
      } catch (const std::filesystem::filesystem_error& e) {
         RCLCPP_ERROR(logger_, "Failed to create directory %s: %s", dir_path.c_str(), e.what());
         return; // Stop processing if directory creation fails
      }
    }

    // 6. Construct file paths for two output files
    std::string objects_filepath = dir_path.string() + "/objects_" + timestamp + ".csv";
    std::string points_filepath = dir_path.string() + "/points_" + timestamp + ".csv";

    // 7. Open output file streams for both files
    std::ofstream objects_file(objects_filepath);
    std::ofstream points_file(points_filepath);
    
    if (!objects_file.is_open()) {
      RCLCPP_ERROR(logger_, "Failed to open objects file: %s", objects_filepath.c_str());
      return;
    }
    if (!points_file.is_open()) {
      RCLCPP_ERROR(logger_, "Failed to open points file: %s", points_filepath.c_str());
      objects_file.close();
      return;
    }

    // 8. Write CSV headers
    // Objects file header (one row per target/marker)
    objects_file << "marker_id,ns,timestamp_sec,timestamp_nanosec,frame_id,"
                 << "type,action,"
                 << "pos_x,pos_y,pos_z,"
                 << "orient_x,orient_y,orient_z,orient_w,"
                 << "scale_x,scale_y,scale_z,"
                 << "color_r,color_g,color_b,color_a,"
                 << "lifetime_sec,lifetime_nanosec,"
                 << "frame_locked,num_points,num_colors,"
                 << "mesh_resource,mesh_use_embedded_materials,text" << std::endl;

    // Points file header (one row per point)
    points_file << "marker_id,marker_ns,point_index,"
                << "x,y,z,"
                << "color_r,color_g,color_b,color_a" << std::endl;

    // 9. Iterate through each Marker in the MarkerArray
    for (size_t i = 0; i < marker_array_data.markers.size(); ++i) {
      const auto& marker = marker_array_data.markers[i];
      
      // Write object/marker data to objects file
      objects_file << marker.id << ","
                   << marker.ns << ","
                   << marker.header.stamp.sec << ","
                   << marker.header.stamp.nanosec << ","
                   << marker.header.frame_id << ","
                   << static_cast<int>(marker.type) << ","
                   << static_cast<int>(marker.action) << ","
                   << marker.pose.position.x << ","
                   << marker.pose.position.y << ","
                   << marker.pose.position.z << ","
                   << marker.pose.orientation.x << ","
                   << marker.pose.orientation.y << ","
                   << marker.pose.orientation.z << ","
                   << marker.pose.orientation.w << ","
                   << marker.scale.x << ","
                   << marker.scale.y << ","
                   << marker.scale.z << ","
                   << marker.color.r << ","
                   << marker.color.g << ","
                   << marker.color.b << ","
                   << marker.color.a << ","
                   << marker.lifetime.sec << ","
                   << marker.lifetime.nanosec << ","
                   << (marker.frame_locked ? 1 : 0) << ","
                   << marker.points.size() << ","
                   << marker.colors.size() << ","
                   << marker.mesh_resource << ","
                   << (marker.mesh_use_embedded_materials ? 1 : 0) << ","
                   << marker.text << std::endl;

      // Write points data to points file
      if (!marker.points.empty()) {
        for (size_t p = 0; p < marker.points.size(); ++p) {
          points_file << marker.id << ","
                     << marker.ns << ","
                     << p << ","
                     << marker.points[p].x << ","
                     << marker.points[p].y << ","
                     << marker.points[p].z << ",";
          
          // If per-point colors are available, use them; otherwise use marker color
          if (p < marker.colors.size()) {
            points_file << marker.colors[p].r << ","
                       << marker.colors[p].g << ","
                       << marker.colors[p].b << ","
                       << marker.colors[p].a;
          } else {
            points_file << marker.color.r << ","
                       << marker.color.g << ","
                       << marker.color.b << ","
                       << marker.color.a;
          }
          points_file << std::endl;
        }
      }
    }

    // 10. Close the files
    objects_file.close();
    points_file.close();

    // 11. Log success
    size_t total_points = 0;
    for (const auto& marker : marker_array_data.markers) {
      total_points += marker.points.size();
    }
    RCLCPP_INFO(logger_, "Successfully wrote MarkerArray data (message #%zu): %zu objects to %s, %zu points to %s",
                index, marker_array_data.markers.size(), objects_filepath.c_str(), 
                total_points, points_filepath.c_str());
  }

private:
  std::string topic_dir_;
};

}  // namespace rosbag2_exporter

#endif  // ROSBAG2_EXPORTER__HANDLERS__MARKER_ARRAY_HANDLER_HPP_
