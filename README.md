Smart Greenhouse IoT System
Overview

The Smart Greenhouse IoT System is an Internet of Things (IoT) project designed to monitor and control greenhouse conditions automatically using an ESP32 microcontroller. The system collects environmental data from sensors such as temperature, humidity, and light intensity, then controls farming devices based on predefined conditions. MQTT is used for communication through a cloud broker, while Node-RED provides a web dashboard for real-time monitoring and remote control.

Main Features
Monitor temperature, humidity, and light intensity in real time.
Automatically control devices such as water pumps, cooling fans, and lighting based on sensor readings.
Monitor and control the greenhouse remotely through a Node-RED dashboard.
Exchange data reliably using the MQTT protocol and a cloud broker.
Support simulation with Wokwi for testing without physical hardware.
Project Structure
TIEULUAN_IOT/ – PlatformIO project containing the ESP32 source code written in C++.
Smart_Greenhouse_NodeRED_Flow.json – Node-RED flow used to build the monitoring dashboard and MQTT communication.
Getting Started
ESP32 Setup
Open the TIEULUAN_IOT project in Visual Studio Code with the PlatformIO extension installed.
Configure the Wi-Fi and MQTT broker information in the source code if needed.
Build and upload the project to the ESP32 board.
If hardware is unavailable, run the project in Wokwi using the provided simulation files.
Node-RED Setup
Install and start Node-RED.
Open the Node-RED web interface.
Import the Smart_Greenhouse_NodeRED_Flow.json file.
Deploy the flow.
Open the dashboard to monitor sensor data and control devices remotely.
Technologies
Microcontroller: ESP32
Programming Language: C++
Development Platform: PlatformIO
Communication Protocol: MQTT
Network: Wi-Fi
Dashboard: Node-RED
Simulation: Wokwi
Sensors: Temperature and humidity sensor, LDR (light sensor)
Actuators: Water pump, cooling fan, LED lighting, relay modules
dịch
Hệ thống Nhà kính Thông minh IoT
Tổng quan

Hệ thống Nhà kính Thông minh IoT là một dự án Internet of Things (IoT) được xây dựng nhằm giám sát và điều khiển môi trường nhà kính bằng vi điều khiển ESP32. Hệ thống thu thập dữ liệu từ các cảm biến như nhiệt độ, độ ẩm và cường độ ánh sáng, sau đó tự động điều khiển các thiết bị canh tác dựa trên các ngưỡng đã được thiết lập. MQTT được sử dụng để truyền dữ liệu thông qua Cloud Broker, trong khi Node-RED cung cấp giao diện trực quan để theo dõi và điều khiển hệ thống từ xa theo thời gian thực.

Tính năng chính
Giám sát nhiệt độ, độ ẩm và cường độ ánh sáng theo thời gian thực.
Tự động điều khiển các thiết bị như máy bơm nước, quạt làm mát và hệ thống chiếu sáng dựa trên dữ liệu từ cảm biến.
Theo dõi và điều khiển nhà kính từ xa thông qua bảng điều khiển Node-RED.
Truyền dữ liệu ổn định và đáng tin cậy bằng giao thức MQTT thông qua Cloud Broker.
Hỗ trợ mô phỏng trên Wokwi để kiểm tra và phát triển hệ thống mà không cần phần cứng thực tế.
Cấu trúc dự án
TIEULUAN_IOT/ – Dự án PlatformIO chứa mã nguồn C++ cho vi điều khiển ESP32.
Smart_Greenhouse_NodeRED_Flow.json – Tệp cấu hình Node-RED dùng để tạo giao diện giám sát và các luồng giao tiếp MQTT.
Hướng dẫn sử dụng
Thiết lập ESP32
Mở thư mục TIEULUAN_IOT bằng Visual Studio Code với tiện ích mở rộng PlatformIO đã được cài đặt.
Cập nhật thông tin Wi-Fi và MQTT Broker trong mã nguồn nếu cần.
Biên dịch và nạp chương trình lên bo mạch ESP32.
Nếu không có phần cứng, có thể mô phỏng dự án trên Wokwi bằng các tệp cấu hình đi kèm.
Thiết lập Node-RED
Cài đặt và khởi động Node-RED.
Truy cập giao diện web của Node-RED.
Nhập tệp Smart_Greenhouse_NodeRED_Flow.json.
Nhấn Deploy để kích hoạt luồng.
Mở bảng điều khiển để theo dõi dữ liệu cảm biến và điều khiển các thiết bị từ xa.
Công nghệ sử dụng
Vi điều khiển: ESP32
Ngôn ngữ lập trình: C++
Nền tảng phát triển: PlatformIO
Giao thức truyền thông: MQTT
Kết nối mạng: Wi-Fi
Giao diện giám sát: Node-RED
Môi trường mô phỏng: Wokwi
Cảm biến: Cảm biến nhiệt độ và độ ẩm, cảm biến ánh sáng LDR
Thiết bị điều khiển: Máy bơm nước, quạt làm mát, đèn LED và các module relay
