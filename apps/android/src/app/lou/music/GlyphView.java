package app.lou.music;

import android.content.Context;
import android.graphics.*;
import android.view.View;

/** Small, resolution-independent icons shared by navigation and playback controls. */
public final class GlyphView extends View {
    private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path path=new Path();
    private String glyph;
    private int color;
    private final float size;
    public GlyphView(Context c,String glyph,int color,float size) {
        super(c); this.glyph=glyph; this.color=color; this.size=size;
        setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_NO);
    }
    public void setGlyph(String value) { glyph=value; invalidate(); }
    public void setInk(int value) { color=value; invalidate(); }
    private void line(Canvas c,float... xy) {
        path.reset(); path.moveTo(xy[0],xy[1]);
        for(int i=2;i<xy.length;i+=2) path.lineTo(xy[i],xy[i+1]);
        c.drawPath(path,p);
    }
    private void solid(Canvas c,float... xy) {
        p.setStyle(Paint.Style.FILL); line(c,xy); p.setStyle(Paint.Style.STROKE);
    }
    @Override protected void onDraw(Canvas c) {
        float s=size*getResources().getDisplayMetrics().density;
        c.save(); c.translate((getWidth()-s)/2,(getHeight()-s)/2); c.scale(s/24,s/24);
        p.setColor(color); p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(1.8f);
        p.setStrokeCap(Paint.Cap.ROUND); p.setStrokeJoin(Paint.Join.ROUND);
        switch(glyph) {
            case "home": line(c,3,11,12,3,21,11); line(c,5,10,5,21,10,21,10,15,14,15,14,21,19,21,19,10); break;
            case "library": line(c,4,5,4,20,8,20,8,5,4,5); line(c,11,4,11,20,15,20,15,4,11,4); line(c,18,6,21,19); break;
            case "playlist": line(c,3,6,16,6); line(c,3,11,16,11); line(c,3,16,11,16); c.drawCircle(18,17,3,p); break;
            case "heart": path.reset(); path.moveTo(12,21); path.cubicTo(9,18,3,14,3,9); path.cubicTo(3,3,9,2,12,7); path.cubicTo(15,2,21,3,21,9); path.cubicTo(21,14,15,18,12,21); c.drawPath(path,p); break;
            case "settings": c.drawCircle(12,12,4,p); c.drawCircle(12,12,8,p); for(int i=0;i<8;i++){c.save();c.rotate(i*45,12,12);line(c,12,2,12,4);c.restore();} break;
            case "search": c.drawCircle(10,10,6,p); line(c,15,15,21,21); break;
            case "play": solid(c,7,4,20,12,7,20,7,4); break;
            case "pause": p.setStyle(Paint.Style.FILL); c.drawRoundRect(7,4,10,20,1,1,p); c.drawRoundRect(14,4,17,20,1,1,p); break;
            case "next": solid(c,4,5,16,12,4,19,4,5); line(c,19,5,19,19); break;
            case "prev": solid(c,20,5,8,12,20,19,20,5); line(c,5,5,5,19); break;
            case "shuffle": line(c,3,6,6,6,17,18,21,18); line(c,18,15,21,18,18,21); line(c,3,18,6,18,10,14); line(c,14,9,17,6,21,6); line(c,18,3,21,6,18,9); break;
            case "music": line(c,10,17,10,6,19,4,19,15); c.drawOval(5,16,10,20,p); c.drawOval(14,14,19,18,p); break;
            case "more": p.setStyle(Paint.Style.FILL); c.drawCircle(12,5,1.8f,p); c.drawCircle(12,12,1.8f,p); c.drawCircle(12,19,1.8f,p); break;
            case "plus": line(c,12,4,12,20); line(c,4,12,20,12); break;
            case "close": line(c,6,6,18,18); line(c,18,6,6,18); break;
            case "back": line(c,15,5,8,12,15,19); break;
            case "folder": line(c,3,19,3,6,10,6,12,9,21,9,21,19,3,19); break;
            case "download": line(c,12,3,12,15); line(c,7,10,12,15,17,10); line(c,4,16,4,21,20,21,20,16); break;
        }
        c.restore();
    }
}
