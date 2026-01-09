#include "motors.h"
#include "sensors.h"

#define LEFT_BTN   34   // Button for Left Priority
#define RIGHT_BTN  35   // Button for Right Priority

int priorityMode = 0;  // 1 = Left Priority, 2 = Right Priority

// ===== Smart Wall Selection =====
void smartWallChoice() {
  update_s();  // Refresh sensor readings

  int L = left_v;
  int F = front_v;
  int R = right_v;

  Serial.print("Smart wall check → L: "); Serial.print(L);
  Serial.print(" F: "); Serial.print(F);
  Serial.print(" R: "); Serial.println(R);

  // Small forward movement to stabilize readings
  moveForwardDistance(80);
  delay(100);

  if (priorityMode == 1) {
    // ===== LEFT PRIORITY =====
    if (L >= F && L >= R) {
      Serial.println("Smart choice → LEFT (more space)");
      stop(); delay(200);
      turnLeftPID(90);
      
    } else if (F >= L && F >= R) {
      Serial.println("Smart choice → STRAIGHT (more space)");
      centralWallFollowPID();
    } else {
      Serial.println("Smart choice → RIGHT (less space, fallback)");
      stop(); delay(200);
      turnRightPID(90);
     
    }
  } 
  else if (priorityMode == 2) {
    // ===== RIGHT PRIORITY =====
    if (R >= F && R >= L) {
      Serial.println("Smart choice → RIGHT (more space)");
      stop(); delay(200);
      turnRightPID(90);
     
    } else if (F >= L && F >= R) {
      Serial.println("Smart choice → STRAIGHT (more space)");
      centralWallFollowPID();
    } else {
      Serial.println("Smart choice → LEFT (less space, fallback)");
      stop(); delay(200);
      turnLeftPID(90);
      
    }
  }
}

// ===== Setup =====
void setup() {
  Serial.begin(115200);
  delay(200);

  Serial.println("=== Central Wall Follower Starting ===");

  off_sensors();
  init_sensors();
  init_motors();

  pinMode(LEFT_BTN, INPUT);   // Assume external pull-down resistors
  pinMode(RIGHT_BTN, INPUT);

  Serial.println("=== Initialization Complete ===");
  Serial.println("Press button 34 for LEFT priority or 35 for RIGHT priority...");

  // Wait until either button is pressed
  while (priorityMode == 0) {
    if (digitalRead(LEFT_BTN) == HIGH) {
      priorityMode = 1;
      Serial.println("LEFT Priority Selected!");
    } else if (digitalRead(RIGHT_BTN) == HIGH) {
      priorityMode = 2;
      Serial.println("RIGHT Priority Selected!");
    }
    delay(10);
  }

  Serial.println("Starting robot!");
}


void loop() {
  update_s(); // Refresh sensor readings

  Serial.print("L: "); Serial.print(left_v);
  Serial.print(" | F: "); Serial.print(front_v);
  Serial.print(" | R: "); Serial.println(right_v);

  bool leftBlocked  = leftWall();
  bool rightBlocked = rightWall();
  bool frontBlocked = frontWall();

  // ======= 1. Dead End =======
  if (frontBlocked && leftBlocked && rightBlocked) {
    Serial.println("Dead end → U-turn");
    stop(); delay(200);
    turnRightPID(90);
    stop(); delay(200);
    turnRightPID(90);
    stop(); delay(200);
    return;
  }

  // ======= 2. Front + Left both out of range → Turn LEFT =======
  else if (front_v == 255 && left_v == 255 && right_v < 255) {
    Serial.println("FRONT & LEFT out of range, RIGHT has wall → Turn LEFT");
    stop(); delay(150);
    turnLeftPID(90);
    moveForwardDistance(50);
    return;
  }

  // ======= 3. Front + Right both out of range → Turn RIGHT =======
  else if (front_v == 255 && right_v == 255 && left_v < 255) {
    Serial.println("FRONT & RIGHT out of range, LEFT has wall → Turn RIGHT");
    stop(); delay(150);
    turnRightPID(90);
    moveForwardDistance(50);
    return;
  }

  // ======= 4. Front + Right blocked → Turn LEFT =======
  else if (frontBlocked && rightBlocked && !leftBlocked) {
    Serial.println("Front + Right blocked → Turn LEFT 90°");
    stop(); delay(200);
    turnLeftPID(90);
    stop(); delay(200);
    moveForwardDistance(50);
    return;
  }

  // ======= 5. Front + Left blocked → Turn RIGHT =======
 else if (frontBlocked && leftBlocked && !rightBlocked) {
    Serial.println("Front + Left blocked → Turn RIGHT 90°");
    stop(); delay(200);
    turnRightPID(90);
    stop(); delay(200);
    moveForwardDistance(50);
    return;
  }

  // ======= 6. Front blocked + Both sides open → Priority =======
  else if (frontBlocked && !leftBlocked && !rightBlocked) {
    Serial.println("Front blocked + Both sides open");

    if (priorityMode == 1) {
      Serial.println("Left Priority → Turn LEFT");
      stop(); delay(300);
      turnLeftPID(90);
    } else {
      Serial.println("Right Priority → Turn RIGHT");
      stop(); delay(300);
      turnRightPID(90);
    }

    stop(); delay(200);
    moveForwardDistance(50);
    return;
  }

  // ======= 7. Corridor (left + right walls) =======
 else if (leftBlocked && rightBlocked && !frontBlocked) {
    Serial.println("Corridor → Central wall follow");
    centralWallFollowPID();
    delay(50);
    return;
  }

  // ======= 8. L-junction → Smart wall choice =======
 else if ((leftBlocked && !rightBlocked && !frontBlocked) ||
      (rightBlocked && !leftBlocked && !frontBlocked)) {
    Serial.println("L-junction or single wall → Smart wall choice");
    smartWallChoice();
    return;
  }

  // ======= 9. Default wide open area =======
  else
  {
  Serial.println("Open area → Move forward");
  centralWallFollowPID();
  delay(5);
  }
  
}
