#pragma once
#include <android/input.h>
#include <android/keycodes.h>
#include <android/log.h>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

// Raw pad state for the guest's DirectInput joystick (guest_input.inc): sticks
// and triggers in -1..1 / 0..1, buttons in the XInput-for-DirectInput order
// (A B X Y LB RB Back Start LS RS) and the d-pad as a hat.
struct GuestPadState {
    float leftX=0,leftY=0,rightX=0,rightY=0,leftTrigger=0,rightTrigger=0;
    uint32_t buttons=0;
    int hatX=0,hatY=0;
};

// Physical gamepads (Bluetooth or USB). The game reads them as a DirectInput
// joystick (GuestPadState). Until it acquires that joystick, and on screens that
// only take the keyboard, buttons, sticks, triggers and the hat are also folded
// into DirectInput scan codes, with a racing layout while driving and a menu
// layout elsewhere. Keys are recomputed from the whole pad state on every
// event, so a button and a stick that both mean "left" never release each other.
class GamepadInput {
public:
    enum Button : unsigned {A,B,X,Y,L1,R1,L2,R2,Start,Select,ThumbL,ThumbR,Up,Down,Left,Right,ButtonCount};
    // Driving actions the player assigns to pad buttons in the overlay (GameActivity.PAD_ACTIONS, same
    // order), with the game's keyboard key for each (speed.exe's key table at 0x8F6E84). -1: no button.
    // Look back is CAM_ACTION_LOOKBACK (L); the blacklist is HUDACTION_PAD_DOWN (B). Engage stays last (Java).
    enum Action : unsigned {Gas,Brake,Handbrake,Camera,ShiftDown,ShiftUp,Nitrous,LookBack,Speedbreaker,Sms,Map,Pause,Blacklist,Engage,ActionCount};
    static constexpr uint8_t actionScan[ActionCount]={0xc8,0xd0,0x39,0x2e,0x1d,0x2a,0x38,0x26,0x9d,0x0f,0x32,0x01,0x30,0x1c};
    // Set from the Java UI thread, read on the input thread; version bumps make refresh() reapply.
    static inline std::array<std::atomic<int>,ActionCount> actionButton{{{R2},{L2},{B},{Y},{L1},{R1},{A},{X},{ThumbR},{Right},{Left},{Start},{Down},{Up}}};
    static inline std::atomic<unsigned> actionVersion{0};
    static void setActions(const int* buttons,unsigned count){
        for(unsigned i=0;i<ActionCount&&i<count;++i)actionButton[i]=buttons[i]>=0&&buttons[i]<int(ButtonCount)?buttons[i]:-1;
        ++actionVersion;
    }
    template<class SetKey>
    bool key(const AInputEvent* event,bool driving,SetKey&& setKey){
        int32_t code=AKeyEvent_getKeyCode(event),action=AKeyEvent_getAction(event);
        int button=buttonFor(code);
        if(button<0){
            if(isGamepad(event)&&action==AKEY_EVENT_ACTION_DOWN&&AKeyEvent_getRepeatCount(event)==0)
                __android_log_print(ANDROID_LOG_INFO,"NFSMW","Gamepad key %d not mapped (device %d)",code,AInputEvent_getDeviceId(event));
            return false;
        }
        if(action!=AKEY_EVENT_ACTION_DOWN&&action!=AKEY_EVENT_ACTION_UP)return true;
        buttons_[button]=action==AKEY_EVENT_ACTION_DOWN;
        apply(driving,setKey);return true;
    }
    template<class SetKey>
    bool motion(const AInputEvent* event,bool driving,SetKey&& setKey){
        if(!(AInputEvent_getSource(event)&AINPUT_SOURCE_CLASS_JOYSTICK))return false;
        auto axis=[&](int32_t which){return AMotionEvent_getAxisValue(event,which,0);};
        stickX_=axis(AMOTION_EVENT_AXIS_X);stickY_=axis(AMOTION_EVENT_AXIS_Y);
        hatX_=axis(AMOTION_EVENT_AXIS_HAT_X);hatY_=axis(AMOTION_EVENT_AXIS_HAT_Y);
        // Android's standard right stick is Z/RZ.
        rightX_=axis(AMOTION_EVENT_AXIS_Z);rightY_=axis(AMOTION_EVENT_AXIS_RZ);
        // Pads report triggers as LTRIGGER/RTRIGGER, BRAKE/GAS or both.
        leftTrigger_=std::fmax(axis(AMOTION_EVENT_AXIS_LTRIGGER),axis(AMOTION_EVENT_AXIS_BRAKE));
        rightTrigger_=std::fmax(axis(AMOTION_EVENT_AXIS_RTRIGGER),axis(AMOTION_EVENT_AXIS_GAS));
        apply(driving,setKey);return true;
    }
    // A pad read by the app itself (XboxUsb.java, DualSenseUsb.java: pads on USB whose kernel driver has no
    // rumble): buttons as bits of Button, axes {left X, left Y, right X, right Y, LT, RT}; the d-pad as buttons.
    template<class SetKey>
    void raw(uint32_t buttons,const float axes[6],bool driving,SetKey&& setKey){
        for(unsigned b=0;b<ButtonCount;++b)buttons_[b]=(buttons>>b)&1u;
        stickX_=axes[0];stickY_=axes[1];rightX_=axes[2];rightY_=axes[3];leftTrigger_=axes[4];rightTrigger_=axes[5];hatX_=hatY_=0;
        apply(driving,setKey);
    }
    // The game switched between menus and driving, or started/stopped reading
    // the pad as a joystick: remap whatever is held.
    template<class SetKey> void refresh(bool driving,SetKey&& setKey){
        if(driving!=driving_||emulate_!=sentEmulation_||postRace_!=sentPostRace_||intro_!=sentIntro_||actionVersion.load()!=sentVersion_)apply(driving,setKey);}
    template<class SetKey> void releaseAll(SetKey&& setKey){
        buttons_.fill(false);stickX_=stickY_=rightX_=rightY_=hatX_=hatY_=leftTrigger_=rightTrigger_=0;apply(driving_,setKey);
    }
    // false while the game reads the pad as a DirectInput joystick.
    void setKeyEmulation(bool emulate){emulate_=emulate;}
    // A post-race screen is up (guestPostRaceMenu): its bar answers only Enter, 1 and 2.
    void setPostRace(bool postRace){postRace_=postRace;}
    // A race intro plays (guestRaceIntro): the face buttons and Start press Enter, which skips it.
    void setIntro(bool intro){intro_=intro;}
    // While driving the game's joystick keeps only the sticks' steering and look axes: buttons, triggers,
    // the hat and the left stick's Y reach the game as the keys the player assigned (apply), so the
    // overlay's assignment holds whatever the game's own controller setup says. In menus the buttons and
    // the hat reach it as keys too (menuScan): the game's own menu buttons (speed.exe's table at 0x8F7400:
    // accept 1, cancel 2, replay 0, start 9) follow a PlayStation pad's DirectInput numbering, and the
    // menu bar shows the keys' icons, which the port swaps for these buttons (d3d9_pad_icons.inc).
    GuestPadState padState()const{
        GuestPadState state;
        state.leftX=stickX_;state.rightX=rightX_;state.rightY=rightY_;
        if(driving_)return state;
        state.leftY=stickY_;
        state.leftTrigger=leftTrigger_;state.rightTrigger=rightTrigger_;
        return state;
    }
    // The key a pad button presses in menus, -1 none. On a post-race screen the bar is Exit (Enter),
    // Stats (2) and Replay (1): B/circle, X/square, Y/triangle as on a console, and A does nothing.
    static int menuScan(unsigned button,bool postRace){
        switch(button){
        case A:return postRace?-1:0x1c;      // FE accept
        case B:return postRace?0x1c:0x01;    // FE cancel
        case X:return 0x03;case Y:return 0x02;          // FE B4 (2), B5 (1)
        case L1:return 0x0a;case R1:return 0x0b;        // FE left/right trigger (9, 0)
        case L2:return 0x04;case R2:return 0x05;        // FE B0 (3), B3 (4)
        case Start:return 0x1c;case Select:return 0x32; // Enter, FE B1 (M)
        case ThumbL:return 0x14;case ThumbR:return 0x10;// FE B2 (T), Q
        default:return -1;
        }
    }
    // The pad button that presses a key now (the menu bar's key icons show it), -1 none.
    static int buttonForScan(unsigned scan,bool driving,bool postRace){
        if(driving){
            for(unsigned action=0;action<ActionCount;++action)if(actionScan[action]==scan&&actionButton[action].load()>=0)return actionButton[action].load();
            return -1;
        }
        static constexpr Button order[]={A,B,X,Y,L1,R1,L2,R2,Select,ThumbL,ThumbR,Start};
        for(Button b:order)if(menuScan(b,postRace)==int(scan))return b;
        return -1;
    }
    static bool isGamepad(const AInputEvent* event){
        int32_t source=AInputEvent_getSource(event);
        return (source&AINPUT_SOURCE_GAMEPAD)==AINPUT_SOURCE_GAMEPAD||(source&AINPUT_SOURCE_JOYSTICK)==AINPUT_SOURCE_JOYSTICK;
    }
private:
    std::array<bool,ButtonCount> buttons_{};
    float stickX_=0,stickY_=0,rightX_=0,rightY_=0,hatX_=0,hatY_=0,leftTrigger_=0,rightTrigger_=0;
    std::array<bool,256> sent_{};
    bool driving_=false,emulate_=true,sentEmulation_=true,postRace_=false,sentPostRace_=false,intro_=false,sentIntro_=false;
    unsigned sentVersion_=0;

public:
    /** The pad button a key code is, -1 for none (also used by the overlay's pad navigation). */
    static int buttonFor(int32_t code){
        switch(code){
        case AKEYCODE_BUTTON_A:case AKEYCODE_BUTTON_1:return A;
        case AKEYCODE_BUTTON_B:case AKEYCODE_BUTTON_2:return B;
        case AKEYCODE_BUTTON_X:case AKEYCODE_BUTTON_3:return X;
        case AKEYCODE_BUTTON_Y:case AKEYCODE_BUTTON_4:return Y;
        case AKEYCODE_BUTTON_L1:case AKEYCODE_BUTTON_5:return L1;
        case AKEYCODE_BUTTON_R1:case AKEYCODE_BUTTON_6:return R1;
        case AKEYCODE_BUTTON_L2:case AKEYCODE_BUTTON_7:return L2;
        case AKEYCODE_BUTTON_R2:case AKEYCODE_BUTTON_8:return R2;
        case AKEYCODE_BUTTON_SELECT:case AKEYCODE_BUTTON_9:case AKEYCODE_BACK:return Select;
        case AKEYCODE_BUTTON_START:case AKEYCODE_BUTTON_10:case AKEYCODE_MENU:return Start;
        case AKEYCODE_BUTTON_THUMBL:case AKEYCODE_BUTTON_11:return ThumbL;
        case AKEYCODE_BUTTON_THUMBR:case AKEYCODE_BUTTON_12:return ThumbR;
        case AKEYCODE_DPAD_UP:return Up;case AKEYCODE_DPAD_DOWN:return Down;
        case AKEYCODE_DPAD_LEFT:return Left;case AKEYCODE_DPAD_RIGHT:return Right;
        case AKEYCODE_DPAD_CENTER:return A;
        default:return -1;
        }
    }
    template<class SetKey> void apply(bool driving,SetKey& setKey){
        std::array<bool,256> want{};
        // Hysteresis keeps a stick resting near the threshold from chattering.
        auto past=[&](float value,unsigned scan){return value>(sent_[scan]?.25f:.4f);};
        bool left=buttons_[Left]||hatX_<-.5f||past(-stickX_,0xcb),right=buttons_[Right]||hatX_>.5f||past(stickX_,0xcd);
        bool up=buttons_[Up]||hatY_<-.5f,down=buttons_[Down]||hatY_>.5f;
        want[0xcb]=left;want[0xcd]=right;
        if(driving){
            // The overlay's assignment (default, as in the Underground 2 port: R2 gas, L2 brake/reverse,
            // B/circle handbrake, Y/triangle camera, L1/R1 shift down/up, A/cross nitrous, X/square look back,
            // R3 speedbreaker, d-pad right SMS, Select map, Start pause, d-pad up engage: Enter). A d-pad
            // direction nobody took still steers, drives or brakes.
            bool taken[ButtonCount]={};
            for(unsigned action=0;action<ActionCount;++action){
                int b=actionButton[action].load();unsigned scan=actionScan[action];
                if(b<0)continue;
                taken[b]=true;
                bool held=buttons_[b]||(b==R2&&past(rightTrigger_,scan))||(b==L2&&past(leftTrigger_,scan))||
                        (b==Left&&hatX_<-.5f)||(b==Right&&hatX_>.5f)||(b==Up&&hatY_<-.5f)||(b==Down&&hatY_>.5f);
                want[scan]=want[scan]||held;
            }
            // The game reads the stick as its joystick's X axis when it holds the pad (padState), not as keys too.
            bool padLeft=!taken[Left]&&(buttons_[Left]||hatX_<-.5f),padRight=!taken[Right]&&(buttons_[Right]||hatX_>.5f);
            want[0xcb]=padLeft||(emulate_&&past(-stickX_,0xcb));
            want[0xcd]=padRight||(emulate_&&past(stickX_,0xcd));
            want[0xc8]=want[0xc8]||(!taken[Up]&&up);want[0xd0]=want[0xd0]||(!taken[Down]&&down);
            if(intro_){
                want[0x01]=false;   // Start skips instead of pausing
                want[0x1c]=want[0x1c]||buttons_[A]||buttons_[B]||buttons_[X]||buttons_[Y]||buttons_[Start];
            }
        }else{
            want[0xc8]=up||past(-stickY_,0xc8);want[0xd0]=down||past(stickY_,0xd0);
            for(unsigned b=A;b<=ThumbR;++b){
                int scan=menuScan(b,postRace_);if(scan<0)continue;
                bool held=buttons_[b]||(b==L2&&past(leftTrigger_,unsigned(scan)))||(b==R2&&past(rightTrigger_,unsigned(scan)));
                want[scan]=want[scan]||held;
            }
        }
        driving_=driving;sentEmulation_=emulate_;sentPostRace_=postRace_;sentIntro_=intro_;sentVersion_=actionVersion.load();
        for(unsigned scan=0;scan<256;++scan)if(want[scan]!=sent_[scan]){sent_[scan]=want[scan];setKey(scan,want[scan]);}
    }
};
