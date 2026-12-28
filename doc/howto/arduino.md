Arduion ESP32

arduino-cli sketch new <sketch_name>

arduino-cli board list
arduino-cli board listall esp32

arduino-cli compile --fqbn esp32:esp32:esp32  --export-binaries <sketch_path>

arduino-cli upload --fqbn esp32:esp32:esp32 --build-path <build_path> --port <port>

arduino-cli monitor --port <port> --config <baud_rate>