package com.nfsmw.androidevolved;

import android.app.NativeActivity;
import android.os.Build;
import android.os.Environment;
import android.provider.Settings;
import android.content.Intent;
import android.net.Uri;
import android.Manifest;
import android.content.pm.PackageManager;
import android.widget.Toast;
import android.widget.TextView;
import android.os.Bundle;
import android.view.Gravity;
import android.view.ViewGroup;
import android.widget.PopupWindow;
import android.graphics.Color;
import android.widget.LinearLayout;
import android.widget.CheckBox;
import android.text.InputFilter;
import android.text.InputType;
import android.view.inputmethod.EditorInfo;
import android.util.DisplayMetrics;

/** Storage permission gateway for the fixed Internal storage/nfsmw directory. */
public final class GameActivity extends NativeActivity {
    static { System.loadLibrary("nfsmw_android"); }
    private boolean requested;
    private boolean foreground;
    // Power log (with the bridge profile flag): the battery's instantaneous
    // current every 5 s, which adb cannot read without root. Samsung reports
    // CURRENT_NOW in mA or uA depending on the model, so the raw value is logged.
    private final android.os.Handler powerHandler = new android.os.Handler(android.os.Looper.getMainLooper());
    private final Runnable powerSample = new Runnable() {
        @Override public void run() {
            android.os.BatteryManager battery = (android.os.BatteryManager) getSystemService(BATTERY_SERVICE);
            Intent state = registerReceiver(null, new android.content.IntentFilter(Intent.ACTION_BATTERY_CHANGED));
            int voltage = state == null ? -1 : state.getIntExtra(android.os.BatteryManager.EXTRA_VOLTAGE, -1);
            int plugged = state == null ? -1 : state.getIntExtra(android.os.BatteryManager.EXTRA_PLUGGED, -1);
            android.util.Log.i("NFSMW", "Power sample: current_now=" + battery.getIntProperty(android.os.BatteryManager.BATTERY_PROPERTY_CURRENT_NOW)
                    + " voltage_mV=" + voltage + " plugged=" + plugged);
            powerHandler.postDelayed(this, 5000);
        }
    };
    private static boolean powerLogEnabled() { return new java.io.File("/sdcard/nfsmw/bridge_profile").exists(); }
    private TextView status;
    private PopupWindow statusWindow;
    private PopupWindow controlsWindow;
    private RacingControlsView touchControls;
    private boolean statusHidden = true;   // status messages go to logcat only, never on screen
    private Runnable statusHideTask;
    private static native void nativeKey(int scan, boolean down);
    private static native void nativeWindowSize(int width, int height);
    private static native boolean nativeDrivingControls();
    private static native boolean nativeRaceIntro();
    private static native int nativeManualGears();
    /** A movie is playing: ends it and returns true (the touch is the skip, not the game's). */
    private static native boolean nativeMovieSkip();
    private static native boolean nativeTextFieldActive();
    private boolean textFieldActive;
    private static native boolean nativeGamepadUsed();
    private static native String nativeTakeNotice();
    private final boolean[] touchKeys=new boolean[256],sentKeys=new boolean[256];
    private boolean tiltLeft,tiltRight,tiltEnabled,tiltCalibrate=true;
    private float tiltFiltered,tiltNeutral,tiltSensitivity=1;
    private boolean tiltInvert;
    private boolean padJoystick;
    private android.hardware.SensorManager tiltSensors;
    private android.hardware.Sensor tiltSensor;
    private final android.hardware.SensorEventListener tiltListener=new android.hardware.SensorEventListener() {
        @Override public void onAccuracyChanged(android.hardware.Sensor sensor,int accuracy) {}
        @Override public void onSensorChanged(android.hardware.SensorEvent event) {
            int rotation=getWindowManager().getDefaultDisplay().getRotation();
            float horizontal=rotation==android.view.Surface.ROTATION_90?-event.values[1]:
                    rotation==android.view.Surface.ROTATION_270?event.values[1]:event.values[0];
            if(tiltCalibrate) {tiltNeutral=horizontal;tiltFiltered=horizontal;tiltCalibrate=false;}
            tiltFiltered+=.2f*(horizontal-tiltFiltered);
            float turn=(tiltFiltered-tiltNeutral)*tiltSensitivity*(tiltInvert?-1:1);
            if(!foreground||!hasWindowFocus()||!tiltEnabled||touchControls==null||!touchControls.isDriving()) {setTiltKeys(false,false);return;}
            setTiltKeys(turn<-(tiltLeft?.5f:.8f),turn>(tiltRight?.5f:.8f));
        }
    };
    private void sendCombinedKey(int scan) {
        boolean held=touchKeys[scan]||(scan==0xcb&&tiltLeft)||(scan==0xcd&&tiltRight);
        if(sentKeys[scan]!=held) {sentKeys[scan]=held;nativeKey(scan,held);}
    }
    private void setTouchKey(int scan,boolean down) {
        // The game's text field (0x5A3790) cancels only on the typed character 27, not on the DirectInput
        // Escape key: with the field open, X types Esc into it instead (and puts the keyboard away).
        // A touch button pressed while a movie plays only skips the movie.
        if(down&&nativeMovieSkip())return;
        if(scan==0x01&&(down?nativeTextFieldActive():escTyped)) {
            if(down){escTyped=true;nativeTypeChars(new int[]{27});hideTyping();}else escTyped=false;
            return;
        }
        touchKeys[scan]=down;sendCombinedKey(scan);
    }
    private boolean escTyped,skipTap;
    private void setTiltKeys(boolean left,boolean right) {tiltLeft=left;tiltRight=right;sendCombinedKey(0xcb);sendCombinedKey(0xcd);}
    private void updateTiltSensor() {
        if(tiltSensors==null)return;tiltSensors.unregisterListener(tiltListener);setTiltKeys(false,false);
        if(foreground&&tiltEnabled&&tiltSensor!=null) {
            tiltCalibrate=true;tiltSensors.registerListener(tiltListener,tiltSensor,android.hardware.SensorManager.SENSOR_DELAY_GAME);
        }
    }
    private android.hardware.input.InputManager inputManager;
    private final android.hardware.input.InputManager.InputDeviceListener gamepadListener=new android.hardware.input.InputManager.InputDeviceListener() {
        @Override public void onInputDeviceAdded(int id) {updateGamepads();}
        @Override public void onInputDeviceRemoved(int id) {updateGamepads();}
        @Override public void onInputDeviceChanged(int id) {updateGamepads();}
    };
    /**
     * Physical gamepads (Bluetooth or USB) drive the game; the touch layer hides while one is connected.
     * Only external devices count: built-in sensors and side keys of several MediaTek phones report
     * themselves as joysticks with X/Y axes, and their resting value used to steer the car by itself.
     * Pads in "keyboard" mode report only KEYBOARD but still have gamepad buttons.
     */
    private void updateGamepads() {
        boolean connected=false;int glyph=0;
        java.util.ArrayList<Integer> accepted=new java.util.ArrayList<>();
        StringBuilder seen=new StringBuilder();
        for(int id:android.view.InputDevice.getDeviceIds()) {
            android.view.InputDevice device=android.view.InputDevice.getDevice(id);
            if(device==null||device.isVirtual())continue;
            int sources=device.getSources();
            boolean buttons=(sources&android.view.InputDevice.SOURCE_GAMEPAD)==android.view.InputDevice.SOURCE_GAMEPAD;
            // Some fingerprint sensors advertise JOYSTICK with only a Z axis.
            boolean stick=(sources&android.view.InputDevice.SOURCE_JOYSTICK)==android.view.InputDevice.SOURCE_JOYSTICK&&
                    device.getMotionRange(android.view.MotionEvent.AXIS_X)!=null&&
                    device.getMotionRange(android.view.MotionEvent.AXIS_Y)!=null;
            boolean keys=(sources&android.view.InputDevice.SOURCE_KEYBOARD)==android.view.InputDevice.SOURCE_KEYBOARD&&
                    device.getKeyboardType()!=android.view.InputDevice.KEYBOARD_TYPE_ALPHABETIC&&
                    device.hasKeys(android.view.KeyEvent.KEYCODE_BUTTON_A)[0];
            boolean pad=device.isExternal()&&(buttons||stick||keys);
            seen.append(seen.length()==0?"":"; ").append(device.getName()).append(" [").append(Integer.toHexString(sources))
                    .append(device.isExternal()?" external":" internal").append(pad?" pad":"").append(']');
            if(pad){connected=true;accepted.add(id);glyph=device.getVendorId()==0x054c?2:Math.max(glyph,1);}
        }
        android.util.Log.i("NFSMW","Input devices: "+seen);
        // Only these devices may move the guest's stick or press its keys.
        int[] ids=new int[accepted.size()];for(int i=0;i<ids.length;++i)ids[i]=accepted.get(i);
        nativeGamepadDevices(ids);
        if(rumble!=null)rumble.setPads(ids);
        // The pads the app reads over USB itself are no Android input devices any more.
        if(xboxUsb!=null&&xboxUsb.active()||dualSenseUsb!=null&&dualSenseUsb.active())connected=true;
        if(dualSenseUsb!=null&&dualSenseUsb.active())glyph=2;else if(xboxUsb!=null&&xboxUsb.active())glyph=1;
        padGlyph=glyph;if(menu!=null)menu.refresh();
        nativePadIconStyle(connected?Math.max(glyph,1):0);   // the game's menu key icons
        if(touchControls!=null)touchControls.setGamepadConnected(connected);
        // The game always holds the pad as a DirectInput joystick (for its force feedback); by default
        // (launcher) its buttons and sticks still reach the game as the keyboard keys it already uses.
        nativeGamepadConnected(connected);
        // A GameSir pad plugged in while playing: its motors are reached over Bluetooth.
        if(gameSirUsb!=null)gameSirUsb.devicesChanged();
    }
    // GPU turbo (gpu_turbo.h): the GPU at its top clock while frames come late, back to the governor after.
    private boolean gpuTurbo=true;
    private static native void nativeGpuTurbo(boolean automatic);
    // FPS and temperatures in a corner, switched in the options (off by default).
    private TelemetryView telemetry;
    private static native int nativePresentedFrames();
    private static native int nativeFrameIntervals(int[] out);
    // Frame generation (Lossless Scaling's LSFG, lsfg_bridge.cpp): the player copies their own Lossless.dll
    // into the game folder (nfsmw). N frames out per game frame, so the game is held at the screen's rate / N
    // for even pacing; off gives the FPS limit back.
    private static native boolean nativeFrameGenerationPrepare(String losslessDll);
    private static native void nativeFrameGeneration(int multiplier,boolean performance,int flowPercent);
    private static native int nativeFrameGenerationShown();
    private boolean frameGenerationReady;
    private int frameGeneration=1;
    private boolean frameGenerationPerformance;
    private int frameGenerationFlow=100;   // flow scale, %: the size LSFG measures motion at (lower: lighter)
    private int screenRefresh=60;
    private void applyFrameGeneration(){
        nativeFrameGeneration(frameGenerationReady?frameGeneration:1,frameGenerationPerformance,frameGenerationFlow);
        nativeFrameLimit(frameGenerationReady&&frameGeneration>1?Math.max(20,screenRefresh/frameGeneration)
                :Integer.parseInt(GameOptions.get(this,GameOptions.FPS)));
    }
    /** The owner's private build carries Lossless.dll in its assets (build.gradle, nfsLosslessDll): copied
     *  once into the app's own files, kept while its size matches. A missing file in other builds. */
    private java.io.File bundledLosslessDll(){
        java.io.File copy=new java.io.File(getFilesDir(),"Lossless.dll");
        try(android.content.res.AssetFileDescriptor asset=getAssets().openFd("lossless/Lossless.dll")){
            if(copy.isFile()&&copy.length()==asset.getLength())return copy;
        }catch(java.io.IOException uncompressedOnly){/* compressed asset: no length, copy below */}
        try(java.io.InputStream in=getAssets().open("lossless/Lossless.dll");
            java.io.OutputStream out=new java.io.FileOutputStream(copy)){
            byte[] buffer=new byte[1<<16];int read;
            while((read=in.read(buffer))>0)out.write(buffer,0,read);
        }catch(java.io.IOException noAsset){copy.delete();}
        return copy;
    }
    private static int indexOfInt(int[] values,int value){for(int i=0;i<values.length;i++)if(values[i]==value)return i;return 0;}
    private void setFrameGeneration(int multiplier,boolean performance){
        frameGeneration=multiplier;frameGenerationPerformance=performance;
        getSharedPreferences("touch_layouts_v1",MODE_PRIVATE).edit().putInt("framegen.multiplier",multiplier)
                .putBoolean("framegen.performance",performance).putInt("framegen.flow",frameGenerationFlow).apply();
        applyFrameGeneration();
    }
    private final Runnable telemetrySample = new Runnable() {
        @Override public void run() {
            if(telemetry==null||telemetry.getVisibility()!=android.view.View.VISIBLE||!foreground)return;
            telemetry.sample(nativePresentedFrames(),frameGenerationReady?nativeFrameGenerationShown():0,GameActivity::nativeFrameIntervals);
            telemetry.setAlpha(touchControls!=null&&touchControls.isEditing()?0:1);   // the editor's panel may sit there
            telemetry.postDelayed(this,250);
        }
    };
    /** Telemetry detail: TelemetryView.OFF, FPS, TEMPERATURES or FULL (with the frame-time graph). */
    private int telemetryLevel(){return Math.max(0,Math.min(TelemetryView.FULL,getSharedPreferences("touch_layouts_v1",MODE_PRIVATE).getInt("telemetry.level",0)));}
    private boolean telemetryStacked(){return getSharedPreferences("touch_layouts_v1",MODE_PRIVATE).getBoolean("telemetry.stacked",true);}
    private void setTelemetryStacked(boolean stacked){
        getSharedPreferences("touch_layouts_v1",MODE_PRIVATE).edit().putBoolean("telemetry.stacked",stacked).apply();
        telemetry.setStacked(stacked);
    }
    private int telemetryCorner(){return Math.max(0,Math.min(3,getSharedPreferences("touch_layouts_v1",MODE_PRIVATE).getInt("telemetry.corner",TelemetryView.TOP_LEFT)));}
    private void setTelemetryCorner(int corner){
        getSharedPreferences("touch_layouts_v1",MODE_PRIVATE).edit().putInt("telemetry.corner",corner).apply();
        telemetry.setCorner(corner);
    }
    private void showTelemetry(int level){
        getSharedPreferences("touch_layouts_v1",MODE_PRIVATE).edit().putInt("telemetry.level",level).apply();
        telemetry.setLevel(level);
        telemetry.setVisibility(level!=TelemetryView.OFF?android.view.View.VISIBLE:android.view.View.GONE);
        telemetry.removeCallbacks(telemetrySample);
        if(level!=TelemetryView.OFF&&foreground)telemetry.post(telemetrySample);
    }
    private int padGlyph;   // the back button the overlay shows: 0 none, 1 Xbox B, 2 PlayStation circle
    private static native void nativePadMenu(boolean open);
    private static native int nativePadMenuState();
    private int padNavHeld,padGuideSeen;private long padNavNext;
    /** The overlay from a pad (main.cpp padMenuInput for pads Android reads, UsbPad.deliver for ours): the
     *  Xbox/PS button opens or closes it, the d-pad or left stick moves (held: repeats), A accepts, B goes
     *  back. While it is open the pads' input goes to it and the game sees them at rest. */
    private final Runnable padMenuTick=new Runnable(){
        @Override public void run(){
            if(!foreground||touchControls==null||menu==null)return;
            touchControls.postDelayed(this,33);
            boolean open=menu.isOpen()&&!GameMenu.promptOpen;
            UsbPad.menuOpen=open;nativePadMenu(open);
            int state=nativePadMenuState()|(UsbPad.menuState&~64);   // USB guide presses come counted (guidePresses)
            int pressed=state&~padNavHeld;padNavHeld=state;
            int presses=UsbPad.guidePresses.get();if(presses!=padGuideSeen){padGuideSeen=presses;pressed|=64;}
            // After a button capture the captured button is still down: nothing counts until all are let go.
            if(padNavMute){pressed=0;if(state==0)padNavMute=false;}
            if(UsbPad.capturing||GameMenu.promptOpen)return;
            if((pressed&64)!=0){if(menu.isOpen())menu.close();else openOptions();return;}
            if(!menu.isOpen())return;
            if((pressed&GameMenu.PAD_ACCEPT)!=0){menu.pad(GameMenu.PAD_ACCEPT);return;}
            if((pressed&GameMenu.PAD_BACK)!=0){menu.pad(GameMenu.PAD_BACK);return;}
            long now=android.os.SystemClock.uptimeMillis();int dirs=state&15;
            if((pressed&15)!=0){menu.pad(Integer.lowestOneBit(pressed&15));padNavNext=now+400;}
            else if(dirs!=0&&now>=padNavNext){menu.pad(Integer.lowestOneBit(dirs));padNavNext=now+110;}
        }
    };
    // The game HUD editor (RacingControlsView, widescreen.c): the four corner zones' boxes and the HUD
    // package on screen, and the player's move of each zone. One layout per screen shape (folded: wider
    // than 4:3, unfolded) and HUD package.
    private static native String nativeHudLayout(float[] out);
    private static native void nativeSetHudOffsets(float[] dxdy);
    private final float[] hudBoxes=new float[28],hudOffsets=new float[12],hudSent=new float[12];
    private String hudMode="",hudKey="";
    private void updateHudLayout(){
        float[] applied=hudSent.clone();
        hudMode=nativeHudLayout(hudBoxes);
        if(!hudMode.isEmpty()&&!touchControls.isHudEditing()&&touchControls.getWidth()>0){
            String key="hud."+(touchControls.getWidth()>=touchControls.getHeight()*4f/3?"wide":"tall")+"."+hudMode;
            if(!key.equals(hudKey)){hudKey=key;loadHudOffsets();}
        }
        touchControls.setHudLayout(hudBoxes,applied);
    }
    private void loadHudOffsets(){
        android.content.SharedPreferences prefs=getSharedPreferences("touch_layouts_v1",MODE_PRIVATE);
        for(int i=0;i<12;i++)hudOffsets[i]=prefs.getFloat(hudKey+"."+i,0);
        sendHudOffsets();
    }
    private void sendHudOffsets(){System.arraycopy(hudOffsets,0,hudSent,0,12);nativeSetHudOffsets(hudSent);}
    private void startHudEditing(){
        touchControls.startHudEditing(hudOffsets,new RacingControlsView.HudEditor(){
            @Override public void moved(float[] offsets){System.arraycopy(offsets,0,hudOffsets,0,12);sendHudOffsets();}
            @Override public void done(boolean save){
                if(!save){loadHudOffsets();return;}
                android.content.SharedPreferences.Editor edit=getSharedPreferences("touch_layouts_v1",MODE_PRIVATE).edit();
                for(int i=0;i<12;i++)edit.putFloat(hudKey+"."+i,hudOffsets[i]);
                edit.apply();
            }
        });
    }
    private static boolean padNavMute;
    private static void padCapture(boolean start){UsbPad.capturing=start;if(!start)padNavMute=true;nativePadCapture(start);}
    // The game's force feedback (nativeRumble) on the controller, the phone or both.
    private Rumble rumble;
    private XboxUsb xboxUsb;
    private DualSenseUsb dualSenseUsb;
    private GameSirPad gameSirUsb;
    private int rumbleMode=Rumble.AUTO;
    private float rumbleStrength=1f,rumbleHandles=1f,rumbleTriggers=.2f,rumbleAdaptive=.6f;
    // speed m/s, gear (0 R, 1 N, 2.. first; -1 none), RPM, throttle 0..1, driven wheel slip, surface type
    private static native void nativeCarState(float[] values);
    private final float[] carState=new float[6];
    private final Runnable rumbleTick=new Runnable(){
        @Override public void run(){
            if(!foreground||touchControls==null||rumble==null)return;
            boolean paused=menu!=null&&menu.isOpen()||GameMenu.promptOpen;
            // Off still updates: the DualSense adaptive triggers have their own setting.
            if(paused)rumble.stop();
            else {nativeCarState(carState);rumble.update(nativeRumble(),rumbleMode,rumbleStrength,nativeDrivingControls(),carState);}
            touchControls.postDelayed(this,33);
        }
    };
    private void saveRumble(){
        getSharedPreferences("touch_layouts_v1",MODE_PRIVATE).edit().putInt("rumble.mode",rumbleMode).putFloat("rumble.strength",rumbleStrength)
                .putFloat("rumble.handles",rumbleHandles).putFloat("rumble.triggers",rumbleTriggers).putFloat("rumble.adaptive",rumbleAdaptive).apply();
        if(rumble!=null){rumble.setPeaks(rumbleHandles,rumbleTriggers);rumble.setAdaptive(rumbleAdaptive);}
    }
    private final Runnable updateControlMode = new Runnable() {
        @Override public void run() {
            if(!foreground||touchControls==null)return;
            touchControls.setGameMode(nativeDrivingControls());
            touchControls.setManualGears(nativeManualGears());   // the shifter: manual transmission or a drag
            updateHudLayout();
            // The game's text field closed (name confirmed, screen left): put the keyboard away too.
            boolean field=nativeTextFieldActive();
            if(textFieldActive&&!field)hideTyping();
            textFieldActive=field;
            // Playing on with the pad after a touch revealed the controls hides them again.
            if(nativeGamepadUsed())touchControls.gamepadUsed();
            String notice=nativeTakeNotice();
            if("server.dll".equals(notice))showNotice(tr("Carrera LAN"),tr("Tu server.dll no es la versión con la que se preparó esta app, así que este teléfono no puede crear una carrera LAN. Sí puedes unirte a una que cree otro jugador. Para crearla, copia en la carpeta nfsmw el server.dll de la misma instalación de PC de donde sacaste speed.exe."));
            touchControls.postDelayed(this,250);
        }
    };
    private void showNotice(String title,String text){
        menu.ask(title+"\n\n"+text,new String[]{tr("Aceptar")},0,null);
    }
    private static native void nativeTypeChars(int[] codes);
    private static native void nativePointer(float x, float y, int phase);
    private static native void nativeLanguage(String language);
    private static native void nativeResolution(int width, int height);
    private static native void nativeFrameLimit(int framesPerSecond);
    private static native void nativeWidescreen(boolean enabled);
    private static native void nativeOnlineServer(String host);
    private static native void nativeNetworkIdentity(long identity);
    private static native void nativeGamepadConnected(boolean connected);
    private static native void nativeGamepadJoystick(boolean joystick);
    private static native int nativeRumble();
    private static native void nativeGamepadDevices(int[] ids);
    private static native void nativeMinimapTop(boolean top);
    private static native void nativeBackBuffers(int count);
    private static native void nativeCpuTextures(boolean enabled);
    private static native void nativePadIconStyle(int style);
    private static native void nativeGpuDriver(String hooks, String temp, String directory, String library);
    private GameMenu menu;
    private static int indexOf(String[] values,String value){for(int i=0;i<values.length;i++)if(values[i].equals(value))return i;return 0;}
    private void saveTilt(){
        getSharedPreferences("touch_layouts_v1",MODE_PRIVATE).edit().putBoolean("tilt.enabled",tiltEnabled)
                .putBoolean("tilt.invert",tiltInvert).putFloat("tilt.sensitivity",tiltSensitivity).apply();
    }
    private void ok(String message){menu.ask(message,new String[]{tr("Aceptar")},0,null);}
    /**
     * The controls' options, drawn like the game's option screens. Every change applies at once, like the
     * game's own options; closing recalibrates tilt, so the phone is held as for playing when Back is pressed.
     */
    private void openOptions(){menu.open(optionsScreen(),this::updateTiltSensor);}
    /** Steps the overlay's language (the launcher's too) and rebuilds the open screen in it. */
    private void stepLanguage(int by){
        int i=0;String code=Lang.code(this);
        while(i<Lang.CHOICES.length&&!Lang.CHOICES[i][0].equals(code))++i;
        Lang.set(this,Lang.CHOICES[(i%Lang.CHOICES.length+by+Lang.CHOICES.length)%Lang.CHOICES.length][0]);
        touchControls.invalidate();menu.replace(optionsScreen());
    }
    private GameMenu.Screen optionsScreen(){
        String[] styles={"classic","xbox","playstation"};
        String[] styleNames={tr("Clásico"),"Xbox","PlayStation"};
        GameOptions.Option fps=GameOptions.find(GameOptions.FPS);
        GameMenu.Screen screen=new GameMenu.Screen(tr("Controles"));
        screen.add(tr("Editar controles")).activate=()->{menu.close();touchControls.startEditing();};
        // Only while racing: the game draws its HUD only then.
        if(!touchControls.isEditing()&&!hudMode.isEmpty()&&!hudKey.isEmpty())
            screen.add(tr("Mover la interfaz del juego")).activate=()->{menu.close();startHudEditing();};
        screen.add(tr("Botones del mando")).activate=this::openPadButtons;
        GameMenu.Item vibration=screen.add(tr("Vibración"));
        String[] rumbleNames={"Desactivada","Automática","Mando","Teléfono","Mando + teléfono"};
        vibration.value=()->tr(rumbleNames[rumbleMode]);
        vibration.left=()->{rumbleMode=(rumbleMode+Rumble.MODES-1)%Rumble.MODES;saveRumble();};
        vibration.right=()->{rumbleMode=(rumbleMode+1)%Rumble.MODES;saveRumble();};
        GameMenu.Item vibrationStrength=screen.add(tr("Intensidad de vibración"));
        vibrationStrength.visible=()->rumbleMode!=Rumble.OFF;
        vibrationStrength.amount=()->(rumbleStrength-.2f)/.8f;   // 20% to 100%
        vibrationStrength.setAmount=v->{rumbleStrength=.2f+.8f*Math.max(0,Math.min(1,v));saveRumble();};
        // Per-motor power, shown while a pad with motors is connected (Xbox One / Series style: handles and triggers).
        GameMenu.Item handles=screen.add(tr("Vibración de empuñaduras"));
        handles.visible=()->(rumbleMode==Rumble.AUTO||rumbleMode==Rumble.CONTROLLER||rumbleMode==Rumble.BOTH)&&rumble!=null&&rumble.padHasMotors();
        handles.amount=()->rumbleHandles;
        handles.setAmount=v->{rumbleHandles=Math.max(0,Math.min(1,v));saveRumble();};
        GameMenu.Item triggers=screen.add(tr("Vibración de gatillos"));
        triggers.visible=()->(rumbleMode==Rumble.AUTO||rumbleMode==Rumble.CONTROLLER||rumbleMode==Rumble.BOTH)&&rumble!=null&&rumble.padHasTriggers();
        triggers.amount=()->rumbleTriggers;
        triggers.setAmount=v->{rumbleTriggers=Math.max(0,Math.min(1,v));saveRumble();};
        // DualSense adaptive triggers (resistance and shake), independent of the vibration mode; empty bar: off.
        GameMenu.Item adaptive=screen.add(tr("Gatillos adaptativos"));
        adaptive.visible=()->rumble!=null&&rumble.padHasAdaptiveTriggers();
        adaptive.amount=()->rumbleAdaptive;
        adaptive.setAmount=v->{rumbleAdaptive=Math.max(0,Math.min(1,v));saveRumble();};
        GameMenu.Item language=screen.add(tr("Idioma"));
        language.value=()->Lang.CHOICES[Math.max(0,indexOf(languageCodes(),Lang.code(this)))][2];
        language.left=()->stepLanguage(-1);language.right=()->stepLanguage(1);
        GameMenu.Item style=screen.add(tr("Estilo de conducción"));
        style.value=()->styleNames[indexOf(styles,touchControls.style())];
        style.left=()->touchControls.setStyle(styles[(indexOf(styles,touchControls.style())+2)%3]);
        style.right=()->touchControls.setStyle(styles[(indexOf(styles,touchControls.style())+1)%3]);
        if(tiltSensor!=null){
            GameMenu.Item tilt=screen.add(tr("Conducción por inclinación"));
            tilt.value=()->tr(tiltEnabled?"Sí":"No");
            tilt.left=tilt.right=()->{tiltEnabled=!tiltEnabled;saveTilt();updateTiltSensor();};
            GameMenu.Item invert=screen.add(tr("Invertir dirección"));
            invert.value=()->tr(tiltInvert?"Sí":"No");
            invert.left=invert.right=()->{tiltInvert=!tiltInvert;saveTilt();};
            invert.visible=()->tiltEnabled;
            GameMenu.Item sensitivity=screen.add(tr("Sensibilidad"));
            sensitivity.amount=()->(tiltSensitivity-1)/3f;   // 1x to 4x
            sensitivity.setAmount=v->{tiltSensitivity=Math.round((1+3*Math.max(0,Math.min(1,v)))*10)/10f;saveTilt();};
            sensitivity.visible=()->tiltEnabled;
        }
        GameMenu.Item generation=screen.add(tr("Generación de fotogramas"));
        // Without Lossless.dll (none in the game folder, not in the APK) the row is greyed out.
        generation.enabled=()->frameGenerationReady;
        generation.value=()->!frameGenerationReady?tr("Falta Lossless.dll")
                :frameGeneration<=1?tr("Apagado"):frameGeneration+"\u00d7";
        if(frameGenerationReady){
            generation.left=()->setFrameGeneration(frameGeneration<=1?3:frameGeneration-1,frameGenerationPerformance);
            generation.right=()->setFrameGeneration(frameGeneration>=3?1:frameGeneration+1,frameGenerationPerformance);
        }
        GameMenu.Item lighter=screen.add(tr("Modo rendimiento"));
        lighter.visible=()->frameGenerationReady&&frameGeneration>1;
        lighter.value=()->tr(frameGenerationPerformance?"Sí":"No");
        lighter.left=lighter.right=()->setFrameGeneration(frameGeneration,!frameGenerationPerformance);
        GameMenu.Item flow=screen.add(tr("Escala de flujo"));
        int[] flows={100,75,50};
        flow.visible=()->frameGenerationReady&&frameGeneration>1;
        flow.value=()->frameGenerationFlow+"%";
        flow.left=()->{frameGenerationFlow=flows[(indexOfInt(flows,frameGenerationFlow)+flows.length-1)%flows.length];setFrameGeneration(frameGeneration,frameGenerationPerformance);};
        flow.right=()->{frameGenerationFlow=flows[(indexOfInt(flows,frameGenerationFlow)+1)%flows.length];setFrameGeneration(frameGeneration,frameGenerationPerformance);};
        GameMenu.Item frames=screen.add(tr(fps.title));
        frames.visible=()->!(frameGenerationReady&&frameGeneration>1);   // held at the screen's rate / N then
        frames.value=()->{String v=GameOptions.get(this,GameOptions.FPS);return v.equals("0")?tr("Sin límite"):v+" FPS";};
        Runnable[] step=new Runnable[2];
        for(int d=0;d<2;d++){int by=d==0?fps.values.length-1:1;step[d]=()->{
            String value=fps.values[(indexOf(fps.values,GameOptions.get(this,GameOptions.FPS))+by)%fps.values.length];
            GameOptions.set(this,GameOptions.FPS,value);nativeFrameLimit(Integer.parseInt(value));};}
        frames.left=step[0];frames.right=step[1];
        GameMenu.Item turbo=screen.add(tr("Turbo de GPU"));
        turbo.value=()->tr(gpuTurbo?"Automático":"Apagado");
        turbo.left=turbo.right=()->{gpuTurbo=!gpuTurbo;nativeGpuTurbo(gpuTurbo);
            getSharedPreferences("touch_layouts_v1",MODE_PRIVATE).edit().putBoolean("gputurbo.auto",gpuTurbo).apply();};
        GameMenu.Item stats=screen.add(tr("Telemetría"));
        String[] levelNames={"Apagado","FPS","Temperaturas","Completa"};
        stats.value=()->tr(levelNames[telemetryLevel()]);
        stats.left=()->showTelemetry((telemetryLevel()+3)%4);
        stats.right=()->showTelemetry((telemetryLevel()+1)%4);
        GameMenu.Item arrangement=screen.add(tr("Disposición de la telemetría"));
        arrangement.visible=()->telemetryLevel()!=TelemetryView.OFF;
        arrangement.value=()->tr(telemetryStacked()?"Apilada":"En una línea");
        arrangement.left=arrangement.right=()->setTelemetryStacked(!telemetryStacked());
        String[] cornerNames={"Arriba a la izquierda","Arriba a la derecha","Abajo a la izquierda","Abajo a la derecha"};
        GameMenu.Item corner=screen.add(tr("Esquina de la telemetría"));
        corner.visible=()->telemetryLevel()!=TelemetryView.OFF;
        corner.value=()->tr(cornerNames[telemetryCorner()]);
        corner.left=()->setTelemetryCorner((telemetryCorner()+3)%4);
        corner.right=()->setTelemetryCorner((telemetryCorner()+1)%4);
        screen.add(tr("Guardar layout con nombre")).activate=this::promptLayoutName;
        screen.add(tr("Cargar layout personalizado")).activate=this::showLayouts;
        screen.buttons=new String[]{tr("Atrás")};
        screen.pressed=b->menu.close();
        return screen;
    }
    private static String[] languageCodes(){String[] codes=new String[Lang.CHOICES.length];for(int i=0;i<codes.length;i++)codes[i]=Lang.CHOICES[i][0];return codes;}
    private void promptLayoutName(){
        GameMenu.prompt(this,tr(touchControls.isRacing()?"Guardar diseño de conducción":"Guardar diseño de menú"),
                tr("Nombre del layout"),24,new String[]{tr("Guardar"),tr("Cancelar")},(button,name)->{
                    if(button!=0)return;
                    if(name.isEmpty()){ok(tr("Escribe un nombre"));return;}
                    ok(touchControls.saveNamedLayout(name)?tr("Layout guardado: %s",name):tr("No se pudo guardar el layout"));
                });
    }
    // Physical controller buttons while driving (gamepad_input.h, GamepadInput::Action order): the action's
    // label and its default button (GamepadInput::Button: A 0, B 1, X 2, Y 3, L1 4, R1 5, L2 6, R2 7,
    // Start 8, Back 9, L3 10, R3 11, d-pad up 12, down 13, left 14, right 15). Android names the
    // PlayStation pad's cross A, circle B, square X, triangle Y. Engage is Enter: into the race, shop or
    // safehouse under the marker; by default on A together with the handbrake, as before the remapping.
    private static final String[] PAD_ACTIONS={"Acelerar","Freno / marcha atrás","Freno de mano","Cambiar cámara",
            "Reducir marcha","Subir marcha","Nitro","Mirar atrás","Speedbreaker","Leer SMS","Mapa del mundo","Pausa",
            "Lista negra","Acción (carrera, tienda)"};
    // As in the Underground 2 port: B handbrake, Y camera, A nitrous, X look back, Start pause; R3 the
    // speedbreaker. The d-pad as the console Most Wanted's own help screen: up engage, left world map,
    // right SMS, down blacklist.
    private static final int[] PAD_DEFAULTS={7,6,1,3,4,5,0,2,11,15,14,8,13,12};
    private static final int[] PAD_BUTTONS={0,1,2,3,4,5,6,7,10,11,8,9,12,13,14,15,-1};   // the order the arrows step through
    private final int[] padActions=PAD_DEFAULTS.clone();
    private static native void nativeGamepadActions(int[] buttons);
    private static native void nativePadCapture(boolean start);
    private static native int nativePadCaptured();
    private void loadPadActions(String saved){
        String[] parts=saved.split(",");
        int[] loaded=PAD_DEFAULTS.clone();
        // Saves of 11 come from before SMS and map were added (other order): they start from the defaults.
        if(parts.length<=PAD_DEFAULTS.length&&parts.length!=11&&!saved.isEmpty())try{
            for(int i=0;i<parts.length;i++){int b=Integer.parseInt(parts[i].trim());for(int known:PAD_BUTTONS)if(known==b)loaded[i]=b;}
        }catch(NumberFormatException broken){loaded=PAD_DEFAULTS.clone();}
        // Saves one shorter come from before the blacklist: their last entry is engage, the blacklist keeps d-pad down.
        int last=PAD_DEFAULTS.length-1;
        if(parts.length==last){loaded[last]=loaded[last-1];loaded[last-1]=PAD_DEFAULTS[last-1];}
        // The world map left Select (the old default) for d-pad left, as on the console.
        if(parts.length<=last&&loaded[10]==9&&indexOfInt(loaded,14)<0)loaded[10]=14;
        System.arraycopy(loaded,0,padActions,0,loaded.length);
        nativeGamepadActions(padActions);
    }
    private void savePadActions(){
        StringBuilder value=new StringBuilder();
        for(int b:padActions)value.append(value.length()==0?"":",").append(b);
        getSharedPreferences("touch_layouts_v1",MODE_PRIVATE).edit().putString("pad.actions",value.toString()).apply();
        nativeGamepadActions(padActions);
    }
    /** One button does one thing: taking a button another action has gives that action this one's old button.
     *  Engage is the exception: it may share its button (Enter next to the handbrake does no harm). */
    private void assignPadButton(int action,int button){
        int engage=PAD_ACTIONS.length-1;
        if(button>=0&&action!=engage)for(int other=0;other<engage;other++)
            if(other!=action&&padActions[other]==button)padActions[other]=padActions[action];
        padActions[action]=button;
        savePadActions();
    }
    private String padButtonName(int button){
        if(button<0)return tr("Ninguno");
        boolean playstation=padGlyph==2||padGlyph==0&&"playstation".equals(touchControls.style());
        switch(button){
            case 0:return playstation?tr("Cruz"):"A";
            case 1:return playstation?tr("Círculo"):"B";
            case 2:return playstation?tr("Cuadrado"):"X";
            case 3:return playstation?tr("Triángulo"):"Y";
            case 4:return playstation?"L1":"LB";
            case 5:return playstation?"R1":"RB";
            case 6:return playstation?"L2":"LT";
            case 7:return playstation?"R2":"RT";
            case 8:return playstation?"Options":"Menu";
            case 9:return playstation?"Share":"View";
            case 10:return playstation?"L3":"LS";
            case 11:return playstation?"R3":"RS";
            case 12:return tr("Cruceta arriba");
            case 13:return tr("Cruceta abajo");
            case 14:return tr("Cruceta izquierda");
            default:return tr("Cruceta derecha");
        }
    }
    /** Tapping an action waits for the button pressed on the controller (main.cpp, capturePad); Cancel or
     *  leaving the game stops waiting. */
    private void capturePadButton(int action){
        padCapture(true);
        menu.ask(tr("Pulsa en el mando el botón para: %s",tr(PAD_ACTIONS[action])),new String[]{tr("Cancelar")},0,b->padCapture(false));
        touchControls.postDelayed(new Runnable(){
            @Override public void run(){
                if(!menu.dialogOpen()){padCapture(false);return;}
                int button=nativePadCaptured();
                if(button<0){touchControls.postDelayed(this,40);return;}
                padCapture(false);
                assignPadButton(action,button);
                menu.dismissDialog();
            }
        },40);
    }
    private void openPadButtons(){
        GameMenu.Screen screen=new GameMenu.Screen(tr("Botones del mando"));
        for(int a=0;a<PAD_ACTIONS.length;a++){
            int action=a;
            GameMenu.Item item=screen.add(tr(PAD_ACTIONS[action]));
            item.value=()->padButtonName(padActions[action]);
            item.activate=()->capturePadButton(action);
            item.left=()->assignPadButton(action,PAD_BUTTONS[(indexOfInt(PAD_BUTTONS,padActions[action])+PAD_BUTTONS.length-1)%PAD_BUTTONS.length]);
            item.right=()->assignPadButton(action,PAD_BUTTONS[(indexOfInt(PAD_BUTTONS,padActions[action])+1)%PAD_BUTTONS.length]);
        }
        screen.add(tr("Restaurar valores predeterminados")).activate=()->{System.arraycopy(PAD_DEFAULTS,0,padActions,0,PAD_DEFAULTS.length);savePadActions();};
        screen.buttons=new String[]{tr("Atrás")};
        screen.pressed=b->openOptions();
        menu.open(screen,this::updateTiltSensor);
    }
    private void showLayouts(){
        java.util.ArrayList<String> names=touchControls.layoutNames();
        if(names.isEmpty()){ok(tr("Todavía no hay layouts guardados para este modo"));return;}
        GameMenu.Screen list=new GameMenu.Screen(tr("Cargar layout"));
        for(String name:names)list.add(name).activate=()->{
            if(touchControls.loadNamedLayout(name))openOptions();
            else ok(tr("No se pudo cargar el layout"));
        };
        list.buttons=new String[]{tr("Atrás")};
        list.pressed=b->openOptions();
        menu.open(list,this::updateTiltSensor);
    }
    private String tr(String spanish,Object... args) {return Lang.t(this,spanish,args);}
    private int dp(int value) { return Math.round(value * getResources().getDisplayMetrics().density); }
    private DirectTyping typing;
    private boolean swallowTap;
    /** Keyboard button: the system keyboard slides up and types straight into the game's text field;
     *  pressing it again (or Enter/Done on the keyboard) puts the keyboard away. */
    private void showTextInput() {
        if(typing==null){
            typing=new DirectTyping(this,new DirectTyping.Sink(){
                @Override public void characters(int[] codes){nativeTypeChars(codes);}
                @Override public void enter(){
                    nativeKey(0x1c,true);typing.postDelayed(()->nativeKey(0x1c,false),80);hideTyping();
                }
            });
            addContentView(typing,new ViewGroup.LayoutParams(1,1));
        }
        if(typing.hasFocus()){hideTyping();return;}
        showTyping();
    }
    private void showTyping(){
        if(typing==null){showTextInput();return;}
        android.view.inputmethod.InputMethodManager ime=
                (android.view.inputmethod.InputMethodManager)getSystemService(INPUT_METHOD_SERVICE);
        boolean focused=typing.requestFocus();
        typing.post(()->{
            // The touch landed on the controls popup, not this window, so ask firmly: the IME otherwise
            // treats an implicit request without a touch on the target as optional.
            boolean shown=ime.showSoftInput(typing,android.view.inputmethod.InputMethodManager.SHOW_FORCED);
            if(Build.VERSION.SDK_INT>=30){android.view.WindowInsetsController insets=getWindow().getInsetsController();
                if(insets!=null)insets.show(android.view.WindowInsets.Type.ime());}
            android.util.Log.i("NFSMW","Typing: keyboard requested, focus="+focused+" shown="+shown);
        });
    }
    private void hideTyping(){
        if(typing==null)return;
        ((android.view.inputmethod.InputMethodManager)getSystemService(INPUT_METHOD_SERVICE))
                .hideSoftInputFromWindow(typing.getWindowToken(),0);
        typing.clearFocus();
    }
    @Override protected void onCreate(Bundle saved) {
        // NetBIOS supplies the PC game's machine identity. Keep a random ID
        // private to this installation (backup is disabled), across upgrades
        // and both APK architectures. The shared game path is not a device ID.
        android.content.SharedPreferences network=getSharedPreferences("network_identity_v1",MODE_PRIVATE);
        long identity=network.getLong("id",0);
        if(identity==0){
            do{identity=java.util.UUID.randomUUID().getLeastSignificantBits();}while(identity==0);
            network.edit().putLong("id",identity).commit();
        }
        nativeNetworkIdentity(identity);
        super.onCreate(saved);
        // NativeActivity asks for adjustResize; the keyboard must slide over the game, not shrink it.
        getWindow().setSoftInputMode(android.view.WindowManager.LayoutParams.SOFT_INPUT_ADJUST_NOTHING);
        // The window's real size: NativeActivity's content rect leaves out the hidden navigation bar
        // (Galaxy A22: 1542x630 of a 1542x720 surface), which stretched the picture vertically.
        getWindow().getDecorView().addOnLayoutChangeListener((view, left, top, right, bottom, oldLeft, oldTop, oldRight, oldBottom) -> {
            if (right - left > 0 && bottom - top > 0 && (right - left != oldRight - oldLeft || bottom - top != oldBottom - oldTop))
                nativeWindowSize(right - left, bottom - top);
        });
        inputManager=(android.hardware.input.InputManager)getSystemService(INPUT_SERVICE);
        tiltSensors=(android.hardware.SensorManager)getSystemService(SENSOR_SERVICE);
        tiltSensor=tiltSensors==null?null:tiltSensors.getDefaultSensor(android.hardware.Sensor.TYPE_ACCELEROMETER);
        android.content.SharedPreferences options=getSharedPreferences("touch_layouts_v1",MODE_PRIVATE);
        tiltEnabled=options.getBoolean("tilt.enabled",false);tiltInvert=options.getBoolean("tilt.invert",false);
        tiltSensitivity=options.getFloat("tilt.sensitivity",1);
        gpuTurbo=options.getBoolean("gputurbo.auto",true);
        nativeGpuTurbo(gpuTurbo);
        loadPadActions(options.getString("pad.actions",""));
        rumbleMode=Math.max(0,Math.min(Rumble.MODES-1,options.getInt("rumble.mode",Rumble.AUTO)));
        rumbleStrength=options.getFloat("rumble.strength",1f);
        rumbleHandles=options.getFloat("rumble.handles",1f);rumbleTriggers=options.getFloat("rumble.triggers",.2f);
        rumbleAdaptive=options.getFloat("rumble.adaptive",.6f);
        xboxUsb=new XboxUsb(this,this::updateGamepads);
        dualSenseUsb=new DualSenseUsb(this,this::updateGamepads);
        gameSirUsb=new GameSirPad(this,this::updateGamepads);
        rumble=new Rumble(this,xboxUsb,dualSenseUsb,gameSirUsb);rumble.setPeaks(rumbleHandles,rumbleTriggers);rumble.setAdaptive(rumbleAdaptive);
        getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        android.view.Display display=getWindowManager().getDefaultDisplay();
        android.view.Display.Mode current=display.getMode();float refresh=60;
        for(android.view.Display.Mode mode:display.getSupportedModes())
            if(mode.getPhysicalWidth()==current.getPhysicalWidth()&&mode.getPhysicalHeight()==current.getPhysicalHeight())
                refresh=Math.max(refresh,mode.getRefreshRate());
        android.view.WindowManager.LayoutParams windowParams=getWindow().getAttributes();
        windowParams.preferredRefreshRate=Math.min(120,refresh);getWindow().setAttributes(windowParams);
        // Launcher options travel as extras; a direct start (adb, recents) falls back to the saved ones.
        Intent launch = getIntent();
        DisplayMetrics metrics = new DisplayMetrics(); getWindowManager().getDefaultDisplay().getRealMetrics(metrics);
        int[] size = GameOptions.renderSize(this, Math.max(metrics.widthPixels, metrics.heightPixels),
                Math.min(metrics.widthPixels, metrics.heightPixels));
        nativeResolution(launch.getIntExtra("renderWidth", size[0]), launch.getIntExtra("renderHeight", size[1]));
        String language = launch.getStringExtra("language");
        nativeLanguage(language != null ? language : GameOptions.language(this));
        nativeFrameLimit(launch.getIntExtra("frameCap", Integer.parseInt(GameOptions.get(this, GameOptions.FPS))));
        // Before the game makes its Vulkan device: the shared images need extensions on it.
        screenRefresh=Math.round(Math.min(120,refresh));
        java.io.File losslessDll=new java.io.File(android.os.Environment.getExternalStorageDirectory(),"nfsmw/Lossless.dll");
        if(!losslessDll.isFile())losslessDll=bundledLosslessDll();
        frameGenerationReady=losslessDll.isFile()&&nativeFrameGenerationPrepare(losslessDll.getPath());
        frameGeneration=options.getInt("framegen.multiplier",1);
        frameGenerationPerformance=options.getBoolean("framegen.performance",false);
        frameGenerationFlow=options.getInt("framegen.flow",100);
        if(frameGenerationReady&&frameGeneration>1)applyFrameGeneration();
        nativeWidescreen(launch.getBooleanExtra("widescreen", GameOptions.get(this, GameOptions.WIDESCREEN).equals("on")));
        String server = launch.getStringExtra("onlineServer");
        nativeOnlineServer(GameOptions.validServer(server) ? server : GameOptions.onlineServer(this));
        nativeMinimapTop(launch.getBooleanExtra("minimapTop", GameOptions.get(this, GameOptions.MINIMAP).equals("top")));
        nativeBackBuffers(launch.getIntExtra("backBuffers", Integer.parseInt(GameOptions.get(this, GameOptions.LATENCY))));
        nativeCpuTextures(launch.getBooleanExtra("cpuTextures", GameOptions.get(this, GameOptions.TEXTURES).equals("cpu")));
        padJoystick = launch.getBooleanExtra("padJoystick", GameOptions.get(this, GameOptions.GAMEPAD).equals("directinput"));
        nativeGamepadJoystick(padJoystick);
        String[] loader = launch.getStringArrayExtra("driverLoader");
        if (loader == null || loader.length != 4) loader = GpuDrivers.loaderArguments(this);
        nativeGpuDriver(loader[0], loader[1], loader[2], loader[3]);
        status = new TextView(this);
        status.setTextColor(Color.WHITE);
        status.setBackgroundColor(0xb0000000);
        status.setTextSize(18);
        status.setPadding(24, 16, 24, 16);
        status.setText("NFS Most Wanted PL\nComprobando memoria interna/nfsmw…");
        // NativeActivity gives its main window surface to Vulkan; use a separate
        // non-interactive popup surface for the diagnostic text.
        statusWindow = new PopupWindow(status, ViewGroup.LayoutParams.WRAP_CONTENT,
                ViewGroup.LayoutParams.WRAP_CONTENT, false);
        statusWindow.setTouchable(false);
        touchControls = new RacingControlsView(this, this::setTouchKey, this::showTextInput,this::openOptions);
        menu = new GameMenu(this);
        menu.padGlyph=()->padGlyph;
        telemetry = new TelemetryView(this);
        // The game treats a click on its text field as confirming it, so that tap is kept from the game:
        // the whole gesture (down, moves, up) only brings the keyboard up. Once the keyboard is out,
        // taps reach the game again (its buttons, or a click to confirm).
        touchControls.setPointer((x,y,phase)->{
            if(phase==0&&nativeMovieSkip()){swallowTap=true;skipTap=true;return;}
            // A tap during a race intro skips it: Enter, held briefly so the game's next keyboard read sees it.
            if(phase==0&&nativeRaceIntro()){swallowTap=true;skipTap=true;nativeKey(0x1c,true);
                touchControls.postDelayed(()->nativeKey(0x1c,false),150);return;}
            if(phase==0){swallowTap=nativeTextFieldActive()&&(typing==null||!typing.hasFocus());skipTap=false;}
            if(swallowTap){if(phase==0&&!skipTap)showTyping();return;}
            nativePointer(x,y,phase);
        });
        // The menus share the controls' window: drawn over them, and invisible to touches while closed.
        android.widget.FrameLayout overlay = new android.widget.FrameLayout(this);
        overlay.addView(touchControls, new android.widget.FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        overlay.addView(telemetry, new android.widget.FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        overlay.addView(menu, new android.widget.FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        telemetry.setLevel(telemetryLevel());telemetry.setCorner(telemetryCorner());telemetry.setStacked(telemetryStacked());
        telemetry.setVisibility(telemetryLevel()!=TelemetryView.OFF?android.view.View.VISIBLE:android.view.View.GONE);
        controlsWindow = new PopupWindow(overlay, ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT, false);
        controlsWindow.setClippingEnabled(false);
        // A non-focusable popup is stacked above the soft keyboard and would take its taps (they reached the
        // game as mouse clicks, confirming the text field); keep it below the keyboard and never resized by it.
        controlsWindow.setInputMethodMode(PopupWindow.INPUT_METHOD_NEEDED);
        controlsWindow.setSoftInputMode(android.view.WindowManager.LayoutParams.SOFT_INPUT_ADJUST_NOTHING);
    }
    public void setStatus(String message) {
        android.util.Log.i("NFSMW", "Status: " + message);
    }
    @Override public void onWindowFocusChanged(boolean focused) {
        super.onWindowFocusChanged(focused);
        if(!focused) {
            if(touchControls!=null)touchControls.releaseAll();
            setTiltKeys(false,false);
            // A name prompt holds the focus over the menu: the controls' window (with the menu) stays.
            if(controlsWindow!=null&&!GameMenu.promptOpen)controlsWindow.dismiss();
        }
        if(focused){
            if(Build.VERSION.SDK_INT>=30){
                android.view.WindowInsetsController insets=getWindow().getInsetsController();
                if(insets!=null){insets.hide(android.view.WindowInsets.Type.systemBars());
                    insets.setSystemBarsBehavior(android.view.WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);}
            }else getWindow().getDecorView().setSystemUiVisibility(android.view.View.SYSTEM_UI_FLAG_FULLSCREEN |
                    android.view.View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | android.view.View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
        }
        if (focused && foreground && statusWindow != null && !statusHidden && !statusWindow.isShowing()) {
            statusWindow.showAtLocation(getWindow().getDecorView(), Gravity.TOP | Gravity.START, 0, 0);
        }
        if (focused && foreground && controlsWindow != null && !controlsWindow.isShowing()) {
            controlsWindow.showAtLocation(getWindow().getDecorView(), Gravity.TOP | Gravity.START, 0, 0);
        }
    }
    // LAN games announce and discover themselves with UDP broadcasts on port 9999;
    // without this lock many devices drop incoming Wi-Fi broadcasts to save power.
    private android.net.wifi.WifiManager.MulticastLock lanBroadcasts;
    private void holdLanBroadcasts(boolean hold) {
        if (lanBroadcasts == null) {
            android.net.wifi.WifiManager wifi = (android.net.wifi.WifiManager) getApplicationContext().getSystemService(WIFI_SERVICE);
            if (wifi == null) return;
            lanBroadcasts = wifi.createMulticastLock("nfsmw-lan");
            lanBroadcasts.setReferenceCounted(false);
        }
        if (hold) lanBroadcasts.acquire(); else lanBroadcasts.release();
    }
    @Override protected void onPause() {
        foreground=false;
        powerHandler.removeCallbacks(powerSample);
        holdLanBroadcasts(false);
        updateTiltSensor();
        if(inputManager!=null)inputManager.unregisterInputDeviceListener(gamepadListener);
        if (statusWindow != null) statusWindow.dismiss();
        if (touchControls != null) {touchControls.removeCallbacks(updateControlMode);touchControls.removeCallbacks(padMenuTick);touchControls.removeCallbacks(rumbleTick);touchControls.releaseAll();}
        if (rumble != null) rumble.stop();
        if (xboxUsb != null) xboxUsb.stop();
        if (dualSenseUsb != null) dualSenseUsb.stop();
        if (gameSirUsb != null) gameSirUsb.stop();
        if (controlsWindow != null) controlsWindow.dismiss();
        super.onPause();
    }
    @Override protected void onResume() {
        super.onResume();
        foreground=true;
        if(powerLogEnabled()){powerHandler.removeCallbacks(powerSample);powerHandler.post(powerSample);}
        holdLanBroadcasts(true);
        updateTiltSensor();
        if(inputManager!=null){inputManager.registerInputDeviceListener(gamepadListener,null);updateGamepads();}
        if(xboxUsb!=null)xboxUsb.start();
        if(dualSenseUsb!=null)dualSenseUsb.start();
        if(gameSirUsb!=null)gameSirUsb.start();
        if(touchControls!=null) {touchControls.removeCallbacks(updateControlMode);touchControls.post(updateControlMode);
            touchControls.removeCallbacks(padMenuTick);touchControls.post(padMenuTick);
            touchControls.removeCallbacks(rumbleTick);touchControls.post(rumbleTick);}
        if(telemetry!=null){telemetry.removeCallbacks(telemetrySample);telemetry.post(telemetrySample);}
        boolean allowed = Build.VERSION.SDK_INT >= 30
                ? Environment.isExternalStorageManager()
                : checkSelfPermission(Manifest.permission.READ_EXTERNAL_STORAGE) == PackageManager.PERMISSION_GRANTED
                    && checkSelfPermission(Manifest.permission.WRITE_EXTERNAL_STORAGE) == PackageManager.PERMISSION_GRANTED;
        if (!allowed && !requested) {
            requested = true;
            Toast.makeText(this, tr("Permite acceso a archivos para leer la carpeta nfsmw de la memoria interna"), Toast.LENGTH_LONG).show();
            if (Build.VERSION.SDK_INT >= 30) {
                startActivity(new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
                        Uri.parse("package:" + getPackageName())));
            } else {
                requestPermissions(new String[]{Manifest.permission.READ_EXTERNAL_STORAGE, Manifest.permission.WRITE_EXTERNAL_STORAGE}, 1);
            }
        }
    }
    @Override public void onRequestPermissionsResult(int code, String[] permissions, int[] results) {
        super.onRequestPermissionsResult(code, permissions, results);
        // NativeActivity may stay resumed when a runtime permission dialog closes.
        if (code == 1 && results.length > 0 && results[0] == PackageManager.PERMISSION_GRANTED) recreate();
        if (code == 7 && gameSirUsb != null) gameSirUsb.devicesChanged();   // Bluetooth, for the GameSir motors
    }
    @Override protected void onDestroy() {
        super.onDestroy();
        // Each launch uses a fresh guest machine in the dedicated :game process.
        android.os.Process.killProcess(android.os.Process.myPid());
    }
}
