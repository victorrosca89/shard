package ro.shard.app;
import android.content.Context; import android.graphics.*; import android.view.*;
public class Wheel extends View {
  public interface Pick { void on(int color, boolean done); }
  private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
  private final Pick pick; private final float[] hsv;
  public Wheel(Context c, int start, Pick pick) { super(c); this.pick = pick; hsv = new float[3]; Color.colorToHSV(start, hsv); }
  private float radius() { return Math.min(getWidth(), getHeight()) / 2f - 24; }
  @Override protected void onMeasure(int w, int h) { int s = MeasureSpec.getSize(w); setMeasuredDimension(s, s * 3 / 4); }
  @Override protected void onDraw(Canvas c) {
    float x = getWidth() / 2f, y = getHeight() / 2f, r = radius();
    p.setStyle(Paint.Style.FILL);
    p.setShader(new SweepGradient(x, y, new int[]{0xffff0000, 0xffffff00, 0xff00ff00, 0xff00ffff, 0xff0000ff, 0xffff00ff, 0xffff0000}, null)); c.drawCircle(x, y, r, p);
    p.setShader(new RadialGradient(x, y, r, 0xffffffff, 0x00ffffff, Shader.TileMode.CLAMP)); c.drawCircle(x, y, r, p);
    p.setShader(null); p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(8); p.setColor(Color.WHITE);
    double a = Math.toRadians(hsv[0]);
    c.drawCircle(x + (float) Math.cos(a) * hsv[1] * r, y + (float) Math.sin(a) * hsv[1] * r, 20, p);
  }
  @Override public boolean onTouchEvent(MotionEvent e) {
    getParent().requestDisallowInterceptTouchEvent(true);
    float dx = e.getX() - getWidth() / 2f, dy = e.getY() - getHeight() / 2f;
    hsv[0] = (float) ((Math.toDegrees(Math.atan2(dy, dx)) + 360) % 360);
    hsv[1] = (float) Math.min(1, Math.hypot(dx, dy) / radius()); hsv[2] = 1;
    invalidate(); pick.on(Color.HSVToColor(hsv), e.getAction() == MotionEvent.ACTION_UP); return true;
  }
}
