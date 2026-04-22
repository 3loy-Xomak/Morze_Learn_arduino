#include <Arduino.h>
#include <U8g2lib.h>

U8G2_SH1106_128X64_NONAME_1_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// Пины
const byte PinTeleg = 8; // Пин моего телеграфного ключа
const byte PinSvet = 9; // Пин светодиода
const byte Buzz = 3; // Пин пищалки
const byte btnUp = 4; // Кнопка вверх
const byte btnDown = 5; // Кнопка вниз
const byte btnReturn = 6; // Кнопка назад
const byte btnEnter = 7; // Кнопка принять

// Время
const unsigned long TimeDotDash = 200; //  Время точки "<"   время тире ">="
const unsigned long Pause_Between_Dots = 1000; // Время молчания телеграфа для фиксации буквы и сравнения
const unsigned long Pause_Between_Latters = 5000; // Время молчания телеграфа для фиксации букв и вывода слова

const unsigned long Pause_Between_Symbols = 300; // Время между символами для авто-проигрывания на пищалке

// Режим
byte mode = 1;  // Изначально первый режим - изучение (+уровни сложности показывать код или нет)
                // второй - печать
                // третий (ВОЗМОЖНО) - изучение слов

// Глобальные для доступа
String CHAR; // Буква случайно выбранная для угадывания
String CODE; // Её код

String Word = ""; // Массив для хранения букв (режим 2)

String teleCode; // Введёный с телеграфа код, для отрисовки на дисплее

byte scope = 0; // Счёт счётчик
byte mistake = 0; // Ошибки счётчик

byte currentItemMenu = 0; // Текущий выбор в меню (стрелка) 0-изучение 1-слова 2-выход
bool btnPress = false; // Нажата ли кнопка в ближайшую секунду (антидребезг)

// Разные переменные
bool startMode1 = false; // Нижняя кнопка которая запускет режим изучения
bool buzzON = false; // Проигрывался ли звук буквы

// Меню пункты
const char* menuItems[] = {"Изучение", "Слова", "Сброс очков"};

// Буквы
// Структура остается той же, но храним letter как массив байт UTF-8
struct MorsePair {
  const char* letter;  // Теперь это указатель на строку в памяти
  String code;
};

const MorsePair MorseChar[] = {
  {"\xD0\x90", ".-"},     // А
  {"\xD0\x91", "-..."},   // Б
  {"\xD0\x92", ".--"},    // В
  {"\xD0\x93", "--."},    // Г
  {"\xD0\x94", "-.."},    // Д
  {"\xD0\x95", "."},      // Е
  {"\xD0\x96", "...-"},   // Ж
  {"\xD0\x97", "--.."},   // З
  {"\xD0\x98", ".."},     // И
  {"\xD0\x99", ".---"},   // Й
  {"\xD0\x9A", "-.-"},    // К
  {"\xD0\x9B", ".-.."},   // Л
  {"\xD0\x9C", "--"},     // М
  {"\xD0\x9D", "-."},     // Н
  {"\xD0\x9E", "---"},    // О
  {"\xD0\x9F", ".--."},   // П
  {"\xD0\xA0", ".-."},    // Р
  {"\xD0\xA1", "..."},    // С
  {"\xD0\xA2", "-"},      // Т
  {"\xD0\xA3", "..-"},    // У
  {"\xD0\xA4", "..-."},   // Ф
  {"\xD0\xA5", "...."},   // Х
  {"\xD0\xA6", "-.-."},   // Ц
  {"\xD0\xA7", "---."},   // Ч
  {"\xD0\xA8", "----"},   // Ш
  {"\xD0\xA9", "--.-"},   // Щ
  {"\xD0\xAA", "--.--"},  // Ъ
  {"\xD0\xAB", "-.--"},   // Ы
  {"\xD0\xAC", "-..--"},  // Ь
  {"\xD0\xAD", "..-.."},  // Э
  {"\xD0\xAE", "..--"},   // Ю
  {"\xD0\xAF", ".-.-"}    // Я
};
const byte sizeMorze = sizeof(MorseChar) / sizeof(MorseChar[0]);

// Вывод на дисплей текста (правильно или нет)
void displayText(String text) {
  u8g2.firstPage();
  do {
    // Квадрат вокрук дисплея
    u8g2.drawFrame(0, 0, 128, 64);

    // Текст в центре
    u8g2.setCursor(10, 30);
    u8g2.print(text);
  } while (u8g2.nextPage());
}

// Вывод на дисплей слова (режим 2)
void displayWord(String text) {
  u8g2.firstPage();
  do {
    // Квадрат вокрук дисплея
    u8g2.drawFrame(0, 0, 128, 64);

    // Текст в центре
    u8g2.setCursor(10, 30);
    u8g2.print("Получилось слово:");
    u8g2.setCursor(40, 45);
    u8g2.print(text);
  } while (u8g2.nextPage());
}

// Вывод на дисплей первый режим - учебный
void displayMode1() {
  u8g2.firstPage();
  do {
    // Заголовок
    u8g2.setCursor(0, 12);
    u8g2.print("Повтори букву");
    u8g2.drawHLine(0, 14, 128);

    // Буква отгадать
    u8g2.setCursor(10, 45);
    u8g2.print(CHAR);
    // Её код
    u8g2.setCursor(5, 30);
    u8g2.print(CODE);
    // Очки
    u8g2.setCursor(70, 25);
    u8g2.print("Счёт - ");
    u8g2.setCursor(110, 25);
    u8g2.print(scope);
    // Ошибки
    u8g2.setCursor(60, 35);
    u8g2.print("Ошибки - ");
    u8g2.setCursor(110, 35);
    u8g2.print(mistake);
    // Введённый код
    u8g2.drawFrame(35, 47, 50, 15);
    u8g2.setCursor(40, 55);
    u8g2.print(teleCode);

  } while (u8g2.nextPage());
}

// Режим 2 - набор текста
void displayMode2() {
  u8g2.firstPage();
  do {
    // Заголовок
    u8g2.setCursor(0, 12);
    u8g2.print("Составление слова");
    u8g2.drawHLine(0, 14, 128);

    // Слово побуквенно
    u8g2.setCursor(10, 40);
    u8g2.print(Word);
    
    
    // Введённый код
    u8g2.drawFrame(35, 47, 50, 15);
    u8g2.setCursor(40, 55);
    u8g2.print(teleCode);

  } while (u8g2.nextPage());
}

// Меню
void displayMenu() {
  u8g2.firstPage();
  do {
    // Заголовок
    u8g2.setCursor(0, 12);
    u8g2.print("Меню");
    u8g2.drawHLine(0, 14, 128);

    // Пункты меню
    for (int i = 0; i < 3; i++) {
      if (i == currentItemMenu) {
        u8g2.setCursor(5, (i + 2) * 12 + 2);
        u8g2.print(">");
      }
      u8g2.setCursor(20, (i + 2) * 12 + 2);
      u8g2.print(menuItems[i]);
    }

  } while (u8g2.nextPage());
}

void setup() {

  Serial.begin(9600);
  //Serial.print(F("\nНачинаем работу\n"));

  // Телеграфный ключ
  pinMode(PinTeleg, INPUT_PULLUP); // Пин телеграфа в HIGH с подтягиванием вроде

  // Светодиод
  pinMode(PinSvet, OUTPUT); // Пин светодиода на вывод
  digitalWrite(PinSvet, LOW); // Светодиод выключить

  // Пищалка
  pinMode(Buzz, OUTPUT); // Пин пищалки на вывод

  // Кнопки
  pinMode(btnDown, INPUT_PULLUP);
  pinMode(btnUp, INPUT_PULLUP);
  pinMode(btnEnter, INPUT_PULLUP);
  pinMode(btnReturn, INPUT_PULLUP);

  // Инициализация дисплея
  u8g2.begin();
  u8g2.enableUTF8Print(); // Включаем поддержку UTF8
  u8g2.setFont(u8g2_font_6x13_t_cyrillic);

  // Инициализация генератора случайных чисел
  randomSeed(analogRead(0));

  // Стартовый экран
  displayMenu(); 
  
}

void rightORnot(String Letter) {
  teleCode = "";
  if (Letter == CODE) {
    //Serial.print(F("\nПравильно!\n"));
    scope++;
    buzzON = false;
    displayText("Правильно!");
    delay(500);
  } else {
    //Serial.print(F("\nНеправильно, попробуй ещё\n"));
    mistake++;
    displayText("Неправильно");
    delay(500);
    displayMode1();
  }
}

void loop() {

  static unsigned long btnTimePress = 0; // Время нажатия кнопки любой

  if (digitalRead(btnUp) != HIGH && !btnPress) {
    //Serial.print(F("Вверх"));
    btnTimePress = millis();
    btnPress = true;
    if (currentItemMenu == 0) {
      currentItemMenu = 2;
    } else {
      currentItemMenu -= 1;
    }
    displayMenu();
  }
  if (digitalRead(btnDown) != HIGH && !btnPress) {
    //Serial.print(F("Вниз"));
    btnTimePress = millis();
    btnPress = true;
    if (currentItemMenu == 2) {
      currentItemMenu = 0;
    } else {
      currentItemMenu++;
    }
    displayMenu();
  }
  if (digitalRead(btnEnter) != HIGH && !btnPress) {
    //Serial.print(F("Выбран режим"));
    btnTimePress = millis();
    btnPress = true;
    //Serial.print(currentItemMenu);
    switch (currentItemMenu) {
      case 0:
        //Serial.print(F("Старт пищалки"));
        mode = 1;
        buzzON = false;
        startMode1 = true;
        break;
      case 1:
        mode = 2;
        displayMode2();
        break;
      case 2:
        //Serial.print(F("!J!"));
        scope = 0;
        mistake = 0;
        break;
    }
  }
  if (digitalRead(btnReturn) != HIGH && !btnPress) {
    //Serial.print(F("Возврат в меню"));
    btnTimePress = millis();
    btnPress = true;

    startMode1 = false;

    displayMenu();
  }
  
  if (millis()-btnTimePress > 500) {
    btnPress = false;
  }

  // Ключ
  static bool isPressed = false; // Нажата ли кнопка
  static unsigned long pressTime = 0; // Время нажатия
  static unsigned long releaseTime = 0; // Время отпускания

  static String Letter = ""; // Массив для хранения символов буквы
  static byte letterIndex = 0; // Индекс массива

  static byte WordIndex = 0; // Индекс массива букв
  
  bool currentState = digitalRead(PinTeleg); // Читаем текущее состояние
  
  // Если режим изучение, рандомно выбираем букву и пропикиваем её, выводим её на дисплей и надо повторить
  if (mode == 1 && !buzzON && startMode1) {
    byte indexGuess = random(sizeMorze);
    CHAR = MorseChar[indexGuess].letter; // Русская буква
    CODE = MorseChar[indexGuess].code; // Её код

    // Вывод на дисплей (наверное надо будет вынести это в основной loop типа if (mode == 1) а остальное по другим условиям
    displayMode1();

    //Serial.print(F("\nТипа вывел на дисплей букву "));
    //Serial.print(CHAR);
    //Serial.print(F(" и её код "));
    //Serial.print(CODE);

    //delay(500);

    // Пропикивание буквы
    for (int j = 0; j < CODE.length(); j++) {
      if (CODE[j] == '.') {
        tone(Buzz, 700);
        delay(100);
        noTone(Buzz);
        delay(Pause_Between_Symbols);
      } else {
        tone(Buzz, 700);
        delay(300);
        noTone(Buzz);
        delay(Pause_Between_Symbols);
      }
    }
    buzzON = true;

  }

  if (letterIndex != 0) {
  // Если индекс не 0, то есть что-то уже было нажато, хоть одна точка есть
    if (millis() - releaseTime >= Pause_Between_Dots) {
      // Если время более Pause_Betwee... то считываем букву
      //Serial.print(F("\nПолучен код: "));
      //Serial.print(Letter);
      for (int i = 0; i < sizeMorze; i++) {
      // Проходим по алфавиту и ищем совпадения
        if (Letter == MorseChar[i].code) {
          // Если есть совпадение то выводим букву
          //Serial.print(F("\nЭто буква - "));
          //Serial.print(MorseChar[i].letter);

          if (mode == 2) {
          // Сохраняем букву в массив букв -> слово и +индекс
          Word += MorseChar[i].letter;
          WordIndex++;
          teleCode = "";
          displayMode2();

          } else {
              rightORnot(Letter);
          }

        }
      }
      
      Letter = "";
      letterIndex = 0;
    }
  }
  if (WordIndex != 0) {
    if (millis() - releaseTime >= Pause_Between_Latters) {
    // Если время более Pause_Latters то показываем что за слово и обнуляем всё
      //Serial.print(F("\nПолучилось слово: "));
      //Serial.print(Word);
      displayWord(Word);
      Word = "";
      WordIndex = 0;
      delay(2000);
      displayMode2();
    }
  }

  // Кнопка нажата (LOW, так как INPUT_PULLUP)
  if (currentState == LOW && !isPressed) {
    pressTime = millis();
    isPressed = true;

    digitalWrite(PinSvet, HIGH);
    tone(Buzz, 700);
  } 
  // Кнопка отпущена и до этого была нажата
  else if (currentState == HIGH && isPressed) {
    releaseTime = millis();
    unsigned long pressDuration = millis() - pressTime;
    isPressed = false;

    digitalWrite(PinSvet, LOW);
    noTone(Buzz);

    // Распознование точек и тире
    if (pressDuration < TimeDotDash) {
      //Serial.print(F("\n."));
      if (letterIndex < 6) {
        Letter += '.';
        letterIndex++;
      } else {
        Letter = "";
        rightORnot(Letter);
      }
    }
    else if (pressDuration >= TimeDotDash) {
      //Serial.print(F("\n-"));
      if (letterIndex < 6) {
        Letter += '-';
        letterIndex++;
      } else {
        Letter = "";
        rightORnot(Letter);
      }
    }
    //Serial.print(F("("));
    //Serial.print(pressDuration);
    //Serial.print(F("ms)"));

    // Для отображения на дисплее после нажатия телеграфа (отслеживание кода нажатий)
    teleCode = Letter;
    if (mode == 1) {
      displayMode1();
    } 
    else if (mode == 2) {
      displayMode2();
    }
  }
  delay(10);
}


