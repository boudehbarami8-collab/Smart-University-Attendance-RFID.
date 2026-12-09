#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// تعريف منافذ قارئ البطاقات RFID
#define SS_PIN 10
#define RST_PIN 9
MFRC522 mfrc522(SS_PIN, RST_PIN);

// تعريف الشاشة LCD (العنوان 0x27، 16 حرف و سطرين)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// تعريف منافذ الصفارة والأضواء
const int buzzerPin = 7;
const int greenLed = 6;
const int redLed = 5;

void setup() {
  Serial.begin(9600); // بدء الاتصال التسلسلي مع الكمبيوتر
  SPI.begin();        // بدء بروتوكول SPI لقارئ البطاقات
  mfrc522.PCD_Init(); // تهيئة قارئ RFID
  
  pinMode(buzzerPin, OUTPUT);
  pinMode(greenLed, OUTPUT);
  pinMode(redLed, OUTPUT);
  
  // تشغيل الشاشة وعرض رسالة الترحيب
  lcd.init();
  lcd.backlight();
  resetScreen();
  
  Serial.println("System Ready. Scan your card...");
}

void loop() {
  // 1. التحقق من وجود بطاقة أمام القارئ وقراءتها
  if (!mfrc522.PICC_IsNewCardPresent() || !mfrc522.PICC_ReadCardSerial()) {
    return;
  }

  // 2. استخراج الرقم التسلسلي للبطاقة (UID) وتحويله لنص
  String uid = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    uid += String(mfrc522.uid.uidByte[i] < 0x10 ? "0" : "");
    uid += String(mfrc522.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();

  // 3. البحث عن اسم الطالب صاحب البطاقة
  String studentName = getStudentName(uid);

  // 4. معالجة النتيجة (مقبول أو مرفوض)
  lcd.clear();
  if (studentName != "UNKNOWN") {
    // إرسال البيانات بصيغة JSON للكمبيوتر ليرفعها للسيت أوتوماتيكياً
    Serial.println("{\"uid\":\"" + uid + "\",\"name\":\"" + studentName + "\",\"status\":\"Present\"}");
    
    // تفاعل بصري وصوتي للقبول
    digitalWrite(greenLed, HIGH);
    tone(buzzerPin, 1500, 250);
    lcd.setCursor(0, 0);
    lcd.print("Present:");
    lcd.setCursor(0, 1);
    lcd.print(studentName);
  } else {
    // تنبيه ببطاقة غير مسجلة
    Serial.println("{\"uid\":\"" + uid + "\",\"status\":\"Unauthorized\"}");
    
    // تفاعل بصري وصوتي للرفض
    digitalWrite(redLed, HIGH);
    tone(buzzerPin, 300, 500);
    lcd.setCursor(0, 0);
    lcd.print("Unknown Card!");
    lcd.setCursor(0, 1);
    lcd.print("UID: " + uid);
  }

  // 5. الانتظار ثانيتين ونصف ثم إعادة النظام لوضع الاستعداد
  delay(2500);
  digitalWrite(greenLed, LOW);
  digitalWrite(redLed, LOW);
  resetScreen();

  // إيقاف قراءة نفس البطاقة بشكل متكرر
  mfrc522.PICC_HaltA();
}

// دالة إعادة الشاشة لوضع الانتظار
void resetScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Univ Attendance");
  lcd.setCursor(0, 1);
  lcd.print("Scan Card...");
}

// قاعدة بيانات الطلبة (اربط كل UID باسم الطالب)
String getStudentName(String cardUID) {
  if (cardUID == "01020304") return "Ahmed Benali";   // الرقم الافتراضي في Wokwi
  if (cardUID == "A34F129B") return "Sara Mansouri";  // بطاقة ثانية للتجربة
  if (cardUID == "89E1203F") return "Yacine Khelifi"; // بطاقة ثالثة للتجربة
  return "UNKNOWN";
}