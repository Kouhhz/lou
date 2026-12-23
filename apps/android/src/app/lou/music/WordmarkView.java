package app.lou.music;

import android.content.Context;
import android.graphics.*;
import android.view.View;

/** The Lou wordmark, drawn as a compact brush signature. */
public final class WordmarkView extends View {
    private final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path path=new Path();
    public WordmarkView(Context context) { super(context); setContentDescription("Lou"); }
    private void stroke(Canvas canvas,float width) {
        paint.setStrokeWidth(width); canvas.drawPath(path,paint);
    }
    @Override protected void onDraw(Canvas c) {
        c.save();
        float scale=Math.min(getWidth()/86f,getHeight()/43f);
        c.translate((getWidth()-86*scale)/2,(getHeight()-43*scale)/2);
        c.scale(scale,scale); c.rotate(-5,43,22);
        paint.setColor(0xfff0eeee); paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeCap(Paint.Cap.ROUND); paint.setStrokeJoin(Paint.Join.ROUND);
        path.reset(); path.moveTo(22,5); path.cubicTo(18,14,12,26,8,35);
        path.cubicTo(17,32,23,31,32,29); stroke(c,5.8f);
        path.reset(); path.moveTo(45,17); path.cubicTo(38,14,31,25,34,30);
        path.cubicTo(38,36,49,28,49,21); path.cubicTo(49,17,46,16,43,18); stroke(c,4.6f);
        path.reset(); path.moveTo(59,16); path.cubicTo(56,23,51,32,57,32);
        path.cubicTo(64,32,70,23,75,15); path.cubicTo(72,23,68,30,72,31);
        path.cubicTo(75,32,79,28,82,25); stroke(c,5.2f);
        paint.setColor(0xffb6b1b1);
        path.reset(); path.moveTo(23,4); path.lineTo(14,24); stroke(c,1.1f);
        path.reset(); path.moveTo(58,16); path.lineTo(54,25); stroke(c,.9f);
        c.restore();
    }
}
