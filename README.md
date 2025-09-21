# 🐟 IoT Wolffia Farming System
### ระบบเพาะเลี้ยงไข่ผำด้วย Internet of Things

<img width="367" height="345" alt="image" src="https://github.com/user-attachments/assets/2c2b2127-1c34-4d1d-84fd-c3ea9d7db896" />

> ระบบควบคุมและตรวจสอบการเพาะเลี้ยงไข่ผำแบบอัตโนมัติด้วยเทคโนโลยี IoT พร้อมเว็บแอปพลิเคชันสำหรับการจัดการและควบคุมระยะไกล

## ✨ คุณสมบัติหลัก

### 🌡️ ระบบตรวจสอบสภาพแวดล้อม
- **ตรวจวัดอุณหภูมิน้ำ** 
- **วัดค่าความเป็นกรด-ด่าง (pH)** 
- **วัดค่าสารอาหารในน้ำ (Ec)**  
- **วัดค่าแสดง (Lux)** 
- **วัดค่าอุณหภูมิภายนอก** 
- **วัดค่าความชื้นภายนอก** 

### 🎛️ ระบบควบคุมอัตโนมัติ
- **ระบบเติมปุ๋ย** - เติมปุ๋ยอัติโนมัติตามเงื่อนไข
- **ระบบให้แสง** - ควบคุมการทำงานของไฟทดแทนแสงอาทิตย์ ตามเวลา
- **ระบบแจ้งเตือน** - แจ้งเตือนค่าต่างๆ ตามเวลา

### 📱 เว็บแอปพลิเคชัน
- **แดชบอร์ดแบบเรียลไทม์** - แสดงข้อมูลสดด้วยเกจ
- **ควบคุมระยะไกล** - เปิด-ปิดอุปกรณ์ผ่านเว็บ
- **บันทึกข้อมูลประวัติ** - เก็บข้อมูลย้อนหลังและสถิติ
- **ระบบการแจ้งเตือน** - แจ้งเตือนตามเวลาทันที

## 🏗️ โครงสร้างโปรเจค

```
iot-fish-farming-system/
├── 📁 Web_Hosting/                # Firebase Web Hosting (Next.js)
│   ├── 📁 firebase/               # Firebase config
│   ├── 📁 public/                 # Static files
│   ├── 📁 src/                    # Source code
│   ├── .env.local                 # Environment variables
│   ├── .eslintrc.js               # ESLint configuration
│   ├── .hintrc                    # HTML hint config
│   ├── eslint.config.mjs          # ESLint config (modern)
│   ├── firebase.json              # Firebase hosting config
│   ├── middleware.ts              # Next.js middleware
│   ├── next.config.js             # Next.js configuration
│   ├── next-env.d                 # Next.js TypeScript definitions
│   ├── package.json               # Dependencies
│   ├── package-lock.json          # Lock file
│   ├── postcss.config.js          # PostCSS configuration
│   ├── postcss.config.mjs         # PostCSS config (modern)
│   ├── tailwind.config.js         # Tailwind CSS config
│   ├── tsconfig.json              # TypeScript config
│   ├── tsconfig.dev.json          # Development TypeScript config
│   └── vercel.json                # Vercel deployment config
├── 📁 Functions/                  # Firebase Cloud Functions
│   ├── 📁 lib/                    # Compiled JavaScript
│   ├── 📁 src/                    # TypeScript source
│   ├── .env.dashboard-4de68       # Environment file
│   ├── .eslintrc.js               # ESLint configuration
│   ├── .firebaserc                # Firebase project config
│   ├── config.example.js          # Configuration example
│   ├── firebase.json              # Firebase functions config
│   ├── package.json               # Dependencies
│   ├── package-lock.json          # Lock file
│   ├── pglite-debug               # Debug file
│   ├── tsconfig.dev.json          # Development TypeScript config
│   └── tsconfig.json              # TypeScript configuration
├── 📁 Esp32s3/                    # ESP32-S3 Main Controller
│   ├── esp32s3_sep13.cpp
├── 📁 Arduino_nano/               # Arduino Nano Sensor Node
│   ├── nano_sep13.ino
├── README.md
├── LICENSE
└── .gitignore
```

## 🚀 การติดตั้งและใช้งาน

### ความต้องการของระบบ
- **Hardware:** ESP32-S3, Arduino Nano, เซนเซอร์ต่างๆ
- **Software:** Arduino IDE 2.0+, Node.js 18+, Firebase CLI
- **Internet:** WiFi connection สำหรับ IoT devices

### 1️⃣ Clone Repository
```bash
git clone https://github.com/yourusername/iot-fish-farming-system.git
cd iot-fish-farming-system
```

### 2️⃣ ติดตั้ง Web Application
```bash
cd Web_Hosting
npm install

cd ../Functions
npm install

# Deploy to Firebase
firebase login
firebase deploy
```

### 3️⃣ อัพโหลดโค้ดไปยัง Hardware
```bash
# สำหรับ ESP32-S3
# เปิด Arduino IDE และโหลดไฟล์ esp32s3_sep13.ino
# ปรับแต่ง WiFi และ Firebase config
# อัพโหลดไปยังบอร์ด ESP32-S3

# สำหรับ Arduino Nano
# เปิดไฟล์ Arduino_nano/nano_sep13.ino
# อัพโหลดไปยังบอร์ด Arduino Nano
```

## 📊 รายละเอียดเซนเซอร์

<img width="683" height="190" alt="image" src="https://github.com/user-attachments/assets/02505502-3cef-4492-91dc-dde63fbf89d3" />

## 📱 ภาพหน้าจอระบบ

<img width="1660" height="815" alt="image" src="https://github.com/user-attachments/assets/f59f1687-b953-492f-9b2c-c8e670e59a34" />

### หน้าควบคุมอุปกรณ์

<img width="1660" height="655" alt="image" src="https://github.com/user-attachments/assets/bbf3ca8b-93d5-48e7-99c4-3d42ad55a3f5" />

### หน้าวิเคราะห์ข้อมูล

<img width="1657" height="736" alt="image" src="https://github.com/user-attachments/assets/aa1d2ec3-7e2c-4e57-8dc9-b3d364cf407e" />

## ⚙️ การกำหนดค่า

<img width="1655" height="565" alt="image" src="https://github.com/user-attachments/assets/828900d5-b594-44bb-a5c6-5402e39d1dd6" />


## 👨‍💻 ผู้พัฒนา

- SUPASIT PUCHUEAR - *Dev* - [@Sofusan01](https://github.com/Sofusan01)
- TANAKAN KAEWPA   - *Dev*
- SUWAT AUPUNNO    - *Dev*


<div align="center">

**🐟 สร้างสรรค์เพื่อการเพาะเลี้ยงที่ยั่งยืน 🐟**

Made with ❤️ for Thai Wolffia

⭐ ถ้าโปรเจคนี้มีประโยชน์ กรุณาให้ Star เพื่อสนับสนุน!

[🌟 Star this repo](https://github.com/yourusername/iot-fish-farming-system) | [🐛 Report Bug](https://github.com/yourusername/iot-fish-farming-system/issues) | [💡 Request Feature](https://github.com/yourusername/iot-fish-farming-system/issues)

</div>
