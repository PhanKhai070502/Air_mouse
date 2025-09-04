#include <Wire.h>
#include <BleMouse.h> // Chỉ phù hợp với bản esp32 dưới 2.0.11...; nếu trên thì phải nhờ chatgpt sửa trong C:\Users\DELL\Documents\Arduino\libraries\ESP32_BLE_Mouse\BleMouse.ccp

uint8_t data[6];
int16_t gyroX, gyroZ;

// Giảm Sensitivity để tăng độ nhạy chuột
int SensitivityX = 300;
int SensitivityZ = 310;
int delayi = 20;
int s_speed = 100;

const int l_but = 17;
const int r_but = 16;
const int h_key = 3;
const int s_down = 1;
const int s_up = 26;
BleMouse bleMouse("Mouse");  // Tên Bluetooth


uint32_t timer;
uint8_t i2cData[14];

const uint8_t IMUAddress = 0x68;
const uint16_t I2C_TIMEOUT = 1000;

uint8_t i2cWrite(uint8_t registerAddress, uint8_t* data, uint8_t length, bool sendStop) {
  Wire.beginTransmission(IMUAddress);
  Wire.write(registerAddress);
  Wire.write(data, length);
  return Wire.endTransmission(sendStop);
}

uint8_t i2cWrite2(uint8_t registerAddress, uint8_t data, bool sendStop) {
  return i2cWrite(registerAddress, &data, 1, sendStop);
}

uint8_t i2cRead(uint8_t registerAddress, uint8_t* data, uint8_t nbytes) {
  uint32_t timeOutTimer;
  Wire.beginTransmission(IMUAddress);
  Wire.write(registerAddress);
  if (Wire.endTransmission(false))
    return 1;
  Wire.requestFrom(IMUAddress, nbytes, (uint8_t)true);
  for (uint8_t i = 0; i < nbytes; i++) {
    if (Wire.available())
      data[i] = Wire.read();
    else {
      timeOutTimer = micros();
      while (((micros() - timeOutTimer) < I2C_TIMEOUT) && !Wire.available());
      if (Wire.available())
        data[i] = Wire.read();
      else
        return 2;
    }
  }
  return 0;
}

void setup() {
  Wire.begin(32, 33);  // SDA = GPIO32, SCL = GPIO33

  i2cData[0] = 7;
  i2cData[1] = 0x00;
  i2cData[3] = 0x00;

  while (i2cWrite(0x19, i2cData, 4, false));
  while (i2cWrite2(0x6B, 0x01, true));
  while (i2cRead(0x75, i2cData, 1));
  delay(100);
  while (i2cRead(0x3B, i2cData, 6));

  timer = micros();
  Serial.begin(115200);
  bleMouse.begin();
  delay(100);

  pinMode(l_but, INPUT_PULLUP);
  pinMode(r_but, INPUT_PULLUP);
  pinMode(h_key, INPUT_PULLUP);
  pinMode(s_down, INPUT_PULLUP);
  pinMode(s_up, INPUT_PULLUP);
}

void loop() {
  while (i2cRead(0x3B, i2cData, 14));

  gyroX = ((i2cData[8] << 8) | i2cData[9]);
  gyroZ = ((i2cData[12] << 8) | i2cData[13]);

  gyroX = gyroX / SensitivityX;
  gyroZ = gyroZ / SensitivityZ * -1;

  if (bleMouse.isConnected()) {
    Serial.print("gyroX: ");
    Serial.print(gyroX);
    Serial.print("   gyroZ: ");
    Serial.println(gyroZ);

    while (digitalRead(h_key) == 0) {}  // Pause

    // Chuột di chuyển
    bleMouse.move(gyroZ, gyroX);

    // ===== NÚT CHUỘT TRÁI (drag để bôi đen) =====
    static bool leftPressed = false;
    if (digitalRead(l_but) == LOW && !leftPressed) {
      bleMouse.press(MOUSE_LEFT);   // Nhấn giữ chuột trái
      leftPressed = true;
    }
    else if (digitalRead(l_but) == HIGH && leftPressed) {
      bleMouse.release(MOUSE_LEFT); // Thả chuột trái
      leftPressed = false;
    }

    // ===== NÚT CHUỘT PHẢI =====
    static bool rightPressed = false;
    if (digitalRead(r_but) == LOW && !rightPressed) {
      bleMouse.press(MOUSE_RIGHT);
      rightPressed = true;
    }
    else if (digitalRead(r_but) == HIGH && rightPressed) {
      bleMouse.release(MOUSE_RIGHT);
      rightPressed = false;
    }

    // ===== CUỘN CHUỘT =====
    static unsigned long scrollTimer = 0;
    static int scrollDelay = 100;      // delay ban đầu (ms)
    const int minDelay = 30;           // nhanh nhất
    const int accelStep = 10;          // giảm delay mỗi vòng lặp khi giữ nút

    // Cuộn xuống
    if (digitalRead(s_down) == LOW) {
      if (millis() - scrollTimer > scrollDelay) {
        bleMouse.move(0, 0, -1);
        Serial.println("Scroll Down");

        // Tăng tốc dần
        if (scrollDelay > minDelay) {
          scrollDelay -= accelStep;
        }
        scrollTimer = millis();
      }
    } else if (digitalRead(s_up) == LOW) {
      if (millis() - scrollTimer > scrollDelay) {
        bleMouse.move(0, 0, 1);
        Serial.println("Scroll Up");

        // Tăng tốc dần
        if (scrollDelay > minDelay) {
          scrollDelay -= accelStep;
        }
        scrollTimer = millis();
      }
    } else {
      // Khi thả nút -> reset tốc độ
      scrollDelay = 100;
    }
  }
  delay(delayi);
}
