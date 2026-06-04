#include <reg51.h>

sbit SERVO_PIN = P2^0; // Servo Control Pin
sbit SW1 = P1^2;       // Button 1
sbit SW2 = P1^3;       // Button 2
sbit TOGGLE_SW = P1^4; // Toggle Button (up/down)

// --- LOOKUP TABLE (Linear) ---
unsigned int code angle_table[50] = {
    15,15,16,16,17,17,18,18,19,19,
    20,20,21,21,22,23,23,24,24,25,
    25,26,26,27,27,28,28,29,30,30,
    31,31,32,32,33,33,34,34,35,35,
    36,36,37,37,38,38,39,39,40,40
};

// Variables
unsigned int current_pos = 49; 
bit direction_up = 1;
bit pinch_detected = 0;  // Flag to track pinch state
bit at_top_position = 0; // Flag to indicate window is at top 

// --- DELAY FUNCTIONS ---

void msdelay(unsigned int time) 
{
    unsigned int i,j;
    for(i=0;i<time;i++)
        for(j=0;j<1275;j++);
}

// TIMER0 DELAY FUNCTION
void servo_delay(unsigned int times)
{
    unsigned int m;
    for(m=0;m<times;m++)
    {
        TMOD = 0x01;  
        TH0 = 0xFF;
        TL0 = 0xD2;   
        TR0 = 1;
        while(TF0 == 0);
        TF0 = 0;
        TR0 = 0;
    }
}

// --- SERVO PULSE FUNCTION ---
void servo_pulse(unsigned int index) {
    SERVO_PIN = 1;
    servo_delay(angle_table[index]); // ON Time
    SERVO_PIN = 0;
    servo_delay(260);                // OFF Time
}

// --- MAIN LOGIC ---

void main() {
    SERVO_PIN = 0;
    SW1 = 1; SW2 = 1; TOGGLE_SW = 1;

    // --- 1. STARTUP: FORCE DOWN ---
    while (current_pos > 0) {
        current_pos--; 
        servo_pulse(current_pos);
        msdelay(10); // CHANGED: Reduced from 20 to 5 for faster startup
    }
    direction_up = 1; 

    while (1) {
        // --- CHECK TOGGLE ---
        if (TOGGLE_SW == 0) {
            if (pinch_detected) {
                // Reset pinch state and allow normal operation
                pinch_detected = 0;
                direction_up = 1; // Resume upward motion
            } else if (at_top_position) {
                // If window is marked as at top, force it down
                direction_up = 0;
                at_top_position = 0; // Reset the top position flag
            } else {
                direction_up = !direction_up; 
            }
            msdelay(300); 
            while(TOGGLE_SW == 0); 
        }

        // --- MODE 1: MANUAL DOWN ---
        if (direction_up == 0) {
            if (current_pos > 0) current_pos--; 
            servo_pulse(current_pos);
        }
        
        // --- MODE 2: AUTOMATIC UP ---
        else {
            // Check if both sensors are pressed (at top position)
            if (SW1 == 0 && SW2 == 0) {
                // Both sensors pressed - mark as at top position and hold
                at_top_position = 1; // Mark window as at top
                servo_pulse(current_pos); // Hold current position
            }
            // Check for pinch detection (only when actively moving up and no sensors pressed before)
            else if (!pinch_detected && !at_top_position && current_pos < 49 && (SW1 == 0 || SW2 == 0)) {
                msdelay(50); // Safety delay to check if it's a real pinch
                if ((SW1 == 0 && SW2 == 1) || (SW1 == 1 && SW2 == 0)) {
                    // Pinch detected! Set flag and start rolling down
                    pinch_detected = 1;
                    direction_up = 0; // Force down direction
                }
            }
            // If pinch is detected, keep rolling down until bottom
            else if (pinch_detected) {
                if (current_pos > 0) {
                    current_pos--; 
                    servo_pulse(current_pos);
                } else {
                    // Already at bottom, just stay there
                    servo_pulse(current_pos);
                }
            }
            // No sensors pressed - move up normally
            else {
                if (current_pos < 49) current_pos++; 
                servo_pulse(current_pos);
            }
        }
        
        // CHANGED: Reduced from 10 to 2. 
        // If this is still too slow, change it to msdelay(1).
        msdelay(2); 
    }
}