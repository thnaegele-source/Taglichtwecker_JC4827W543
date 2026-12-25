#include "Global.h"

// ======================================
// SUNRISE ANIMATION
// ======================================
void updateSunrise() {
  if (sunsetRunning) {
    sunsetRunning = false;
    screenSunsetStartTime = 0;
    Serial.println("Sunset gestoppt - Sunrise hat Priorität");
  }
  
  static bool initialized = false;
  
  if (sunriseRunning && !initialized) {
    sunriseStartTime = millis();
    screenSunriseStartTime = millis();
    initialized = true;
    Serial.println("Sonnenaufgang initialisiert - Zug fährt los!");
    Serial.println("Bildschirm-Sonnenaufgang gestartet!");
  }
  
  if (!sunriseRunning) {
    initialized = false;
    screenSunriseStartTime = 0;
    return;
  }
  
  unsigned long currentTime = millis();
  unsigned long elapsed = currentTime - sunriseStartTime;
  unsigned long totalDuration = (unsigned long)alarmSettings.sunriseDuration * 60000UL;
  
  if (elapsed >= totalDuration) {
    strip.setBrightness(alarmSettings.maxBrightness);
    for (int i = 0; i < strip.numPixels(); i++) {
      strip.setPixelColor(i, strip.Color(255, 180, 100));
    }
    strip.show();
    sunriseRunning = false;
    screenSunriseStartTime = 0;
    lightOn = true;
    Serial.println("Sonnenaufgang BEENDET");
    Serial.println("Bildschirm-Sonnenaufgang beendet!");
    if (alarmLight && therapySettings.afterAlarm) startTherapy(true);
    alarmLight = false;
    return;
  }
  
  float progress = (float)elapsed / totalDuration;
  uint8_t brightness = (uint8_t)(progress * alarmSettings.maxBrightness);
  strip.setBrightness(brightness);
  
  int numPixels = strip.numPixels();
  int waggonLength = numPixels / 3;
  int transitionLength = 150;
  
  struct Color {
    uint8_t r, g, b;
  };
  
  Color colors[6] = {
    {10, 5, 120},
    {60, 10, 220},
    {255, 0, 0},
    {255, 50, 0},
    {255, 160, 10},
    {255, 180, 100}
  };
  
  float segmentLength = waggonLength + transitionLength;
  float trainLength = segmentLength * 5 + numPixels;
  float trainFront = progress * trainLength;
  
  for (int i = 0; i < numPixels; i++) {
    float distanceFromFront = trainFront - i;
    
    uint8_t r, g, b;
    
    if (distanceFromFront < 0) {
      r = 0; g = 0; b = 0;
    }
    else if (distanceFromFront < segmentLength * 5) {
      int segment = (int)(distanceFromFront / segmentLength);
      float posInSegment = distanceFromFront - (segment * segmentLength);
      
      if (posInSegment < waggonLength) {
        r = colors[segment].r;
        g = colors[segment].g;
        b = colors[segment].b;
      }
      else {
        float t = (posInSegment - waggonLength) / transitionLength;
        t = (1.0 - cos(t * 3.14159)) / 2.0;
        
        r = (uint8_t)(colors[segment].r + (colors[segment+1].r - colors[segment].r) * t);
        g = (uint8_t)(colors[segment].g + (colors[segment+1].g - colors[segment].g) * t);
        b = (uint8_t)(colors[segment].b + (colors[segment+1].b - colors[segment].b) * t);
      }
    }
    else {
      r = 255; g = 180; b = 100;
    }
    
    strip.setPixelColor(i, strip.Color(r, g, b));
  }
  
  strip.show();
  
  static unsigned long lastDebug = 0;
  if (millis() - lastDebug > 1000) {
    Serial.printf("Sek %.0f - Front: %.1f\n", elapsed/1000.0, trainFront);
    lastDebug = millis();
  }
}

// ======================================
// SUNSET ANIMATION
// ======================================
void updateSunset() {
  if (sunriseRunning) {
    sunriseRunning = false;
    screenSunriseStartTime = 0;
    Serial.println("Sunrise gestoppt - Sunset hat Priorität");
  }
  
  static bool initialized = false;
  
  if (sunsetRunning && !initialized) {
    sunsetStartTime = millis();
    screenSunsetStartTime = millis();
    initialized = true;
    Serial.println("Sonnenuntergang initialisiert!");
    Serial.println("Bildschirm-Sonnenuntergang gestartet!");
  }
  
  if (!sunsetRunning) {
    initialized = false;
    screenSunsetStartTime = 0;
    return;
  }
  
  unsigned long currentTime = millis();
  unsigned long elapsed = currentTime - sunsetStartTime;
  unsigned long totalDuration = (unsigned long)sunsetSettings.duration * 60000UL;
  
  if (elapsed >= totalDuration) {
    strip.setBrightness(sunsetSettings.maxBrightness);
    for (int i = 0; i < strip.numPixels(); i++) {
      strip.setPixelColor(i, strip.Color(80, 0, 0));
    }
    strip.show();
    sunsetRunning = false;
    screenSunsetStartTime = 0;
    lightOn = true;
    Serial.println("Sonnenuntergang BEENDET - Einschlaflicht aktiv");
    return;
  }
  
  float progress = (float)elapsed / totalDuration;
  uint8_t brightness = (uint8_t)(progress * sunsetSettings.maxBrightness);
  strip.setBrightness(brightness);
  
  int numPixels = strip.numPixels();
  int waggonLength = numPixels / 3;
  int transitionLength = 150;
  
  struct Color {
    uint8_t r, g, b;
  };
  
  Color colors[6] = {
    {255, 180, 100},
    {255, 140, 60},
    {255, 80, 20},
    {200, 30, 10},
    {150, 10, 5},
    {80, 0, 0}
  };
  
  float segmentLength = waggonLength + transitionLength;
  float trainLength = segmentLength * 5 + numPixels;
  float trainFront = progress * trainLength;
  
  for (int i = 0; i < numPixels; i++) {
    float distanceFromFront = trainFront - i;
    
    uint8_t r, g, b;
    
    if (distanceFromFront < 0) {
      r = 0; g = 0; b = 0;
    }
    else if (distanceFromFront < segmentLength * 5) {
      int segment = (int)(distanceFromFront / segmentLength);
      float posInSegment = distanceFromFront - (segment * segmentLength);
      
      if (posInSegment < waggonLength) {
        r = colors[segment].r;
        g = colors[segment].g;
        b = colors[segment].b;
      }
      else {
        float t = (posInSegment - waggonLength) / transitionLength;
        t = (1.0 - cos(t * 3.14159)) / 2.0;
        
        r = (uint8_t)(colors[segment].r + (colors[segment+1].r - colors[segment].r) * t);
        g = (uint8_t)(colors[segment].g + (colors[segment+1].g - colors[segment].g) * t);
        b = (uint8_t)(colors[segment].b + (colors[segment+1].b - colors[segment].b) * t);
      }
    }
    else {
      r = 80; g = 0; b = 0;
    }
    
    strip.setPixelColor(i, strip.Color(r, g, b));
  }
  
  strip.show();
  
  static unsigned long lastDebug = 0;
  if (millis() - lastDebug > 1000) {
    Serial.printf("Sunset - Sek %.0f - Front: %.1f\n", elapsed/1000.0, trainFront);
    lastDebug = millis();
  }
}
