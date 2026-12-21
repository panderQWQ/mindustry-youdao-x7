package mindustry.android;

import arc.Core;
import arc.Input;
import arc.input.InputEventQueue;
import arc.input.KeyCode;
import java.util.Arrays;

/**
 * arc.Input 的 GLES 实现：完整多点触控。
 * 每个设备触点 slot 分配一个独立的内部 pointer 索引，按 pointer 分别入队
 * touchDown/touchDragged/touchUp，供 GestureDetector 与 MobileInput 正确识别
 * 双指缩放、平移与建造点击。此前所有触点都用 pointer 0，导致多点手势退化。
 */
public class GlesInput extends Input {
    private static final int MAX = 10;
    private final int[] touchX = new int[MAX];
    private final int[] touchY = new int[MAX];
    private final int[] deltaX = new int[MAX];
    private final int[] deltaY = new int[MAX];
    private final boolean[] touched = new boolean[MAX];
    /** slotOf[internal] = 设备触点 slot；-1 表示空闲 */
    private final int[] slotOf = new int[MAX];

    private boolean justTouched;
    private long lastEventTime = System.nanoTime();
    private int mouseX, mouseY; // 主显示坐标，供无参 mouseX()/mouseY() 使用
    private final InputEventQueue queue = new InputEventQueue();

    public GlesInput() {
        Arrays.fill(slotOf, -1);
    }

    private int findBySlot(int slot) {
        for (int i = 0; i < MAX; i++) if (slotOf[i] == slot) return i;
        return -1;
    }

    private int freeIndex() {
        for (int i = 0; i < MAX; i++) if (slotOf[i] == -1) return i;
        return -1;
    }

    public void touchDown(int slot, int x, int y) {
        int idx = findBySlot(slot);
        if (idx >= 0) return; // 同一 slot 重复按下，忽略
        idx = freeIndex();
        if (idx < 0) return;
        slotOf[idx] = slot;
        touchX[idx] = x;
        touchY[idx] = y;
        deltaX[idx] = 0;
        deltaY[idx] = 0;
        touched[idx] = true;
        mouseX = x;
        mouseY = y;
        justTouched = true;
        lastEventTime = System.nanoTime();
        queue.touchDown(x, y, idx, KeyCode.mouseLeft);
    }

    public void touchMove(int slot, int x, int y) {
        int idx = findBySlot(slot);
        if (idx < 0) return;
        deltaX[idx] = x - touchX[idx];
        deltaY[idx] = y - touchY[idx];
        touchX[idx] = x;
        touchY[idx] = y;
        mouseX = x;
        mouseY = y;
        lastEventTime = System.nanoTime();
        queue.touchDragged(x, y, idx);
    }

    public void touchUp(int slot, int x, int y) {
        int idx = findBySlot(slot);
        if (idx < 0) return;
        touchX[idx] = x;
        touchY[idx] = y;
        touched[idx] = false;
        slotOf[idx] = -1;
        mouseX = x;
        mouseY = y;
        lastEventTime = System.nanoTime();
        queue.touchUp(x, y, idx, KeyCode.mouseLeft);
    }

    public void keyEvent(KeyCode code, boolean down) {
        lastEventTime = System.nanoTime();
        if (down) queue.keyDown(code); else queue.keyUp(code);
    }

    void update() {
        queue.setProcessor(inputMultiplexer); // 同 SdlInput/AndroidInput：drain 前必须接上 multiplexer
        queue.drain();
    }

    @Override public int mouseX() { return mouseX; }
    @Override public int mouseX(int pointer) { return pointer >= 0 && pointer < MAX ? touchX[pointer] : 0; }
    @Override public int deltaX() { return deltaX(0); }
    @Override public int deltaX(int pointer) { return pointer >= 0 && pointer < MAX ? deltaX[pointer] : 0; }
    @Override public int mouseY() { return mouseY; }
    @Override public int mouseY(int pointer) { return pointer >= 0 && pointer < MAX ? touchY[pointer] : 0; }
    @Override public int deltaY() { return deltaY(0); }
    @Override public int deltaY(int pointer) { return pointer >= 0 && pointer < MAX ? deltaY[pointer] : 0; }
    @Override public boolean isTouched() { return getTouches() > 0; }
    @Override public int getTouches() {
        int n = 0;
        for (boolean t : touched) if (t) n++;
        return n;
    }
    @Override public boolean justTouched() { boolean j = justTouched; justTouched = false; return j; }
    @Override public boolean isTouched(int pointer) { return pointer >= 0 && pointer < MAX && touched[pointer]; }
    @Override public long getCurrentEventTime() { return lastEventTime; }
}
