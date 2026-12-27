### Python Virtual Environment
- creating virtual env
```
python -m venv your_env_name
```
```
cd your_env_name
```
```
your_env_name\Scripts\activate
```
- installing esptool and platformio
```
pip install esptool
```
```
pip install -U platformio
```
### Check Hardware
```
esptool --port COM3 chip-id
```
```
esptool --port COM3 read-mac
```
```
esptool --port COM3 flash-id
```
###  Project Build
```
cd projectname
```
```
pio --version
```
```
pio device list
```
- build project
```
pio run
```
- upload project to mcu
```
pio run -t upload --upload-port COM3
```
- upload data/index.html as index.html
```
pio run -t uploadfs
```
```
pio run -t uploadfs --upload-port COM3
```
### Project Structure
```
projectname/
├── src/
│    ├── main.cpp
├── platformio.ini
```