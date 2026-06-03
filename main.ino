const uint8_t LED_PIN =
#ifdef LED_BUILTIN
  LED_BUILTIN;
#else
  25;
#endif

void setup() {
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_PIN, HIGH);
  delay(500);
  digitalWrite(LED_PIN, LOW);
  delay(500);
}
