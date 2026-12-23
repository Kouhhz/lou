package app.lou.music;

import android.content.Context;
import android.graphics.*;
import android.view.View;
import java.util.Random;

/** Red ink texture for the Lou brand banner. */
public final class WaveArt extends View {
    private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Random random=new Random();
    public WaveArt(Context c) { super(c); setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_NO); }
    @Override protected void onDraw(Canvas c) {
        float w=getWidth(), h=getHeight();
        if(w<=0||h<=0) return;
        p.setStyle(Paint.Style.FILL);
        p.setShader(new LinearGradient(0,0,w,h,new int[]{0xff16090b,0xff090909,0xff16090b},null,Shader.TileMode.CLAMP));
        c.drawRect(0,0,w,h,p); p.setShader(null);
        random.setSeed(4521);
        for(int i=0;i<850;i++) {
            float x=random.nextFloat()*w, y=random.nextFloat()*h;
            float edge=Math.min(x,w-x)/w;
            if(edge>.22f && random.nextFloat()>.12f) continue;
            int alpha=25+random.nextInt(edge<.12f?135:55);
            p.setColor((alpha<<24)|0x00ef000a);
            float r=(.35f+random.nextFloat()*1.2f)*getResources().getDisplayMetrics().density;
            c.drawCircle(x,y,r,p);
        }
        p.setStyle(Paint.Style.STROKE); p.setStrokeCap(Paint.Cap.ROUND);
        for(int i=0;i<34;i++) {
            boolean left=i%2==0;
            float x=left?random.nextFloat()*w*.14f:w-random.nextFloat()*w*.14f;
            float y=random.nextFloat()*h;
            p.setColor((35+random.nextInt(80))<<24|0x00ed0009);
            p.setStrokeWidth((.5f+random.nextFloat()*1.8f)*getResources().getDisplayMetrics().density);
            c.drawLine(x,y,x+(left?1:-1)*w*.045f,y-h*.08f,p);
        }
        p.setStyle(Paint.Style.FILL);
    }
}
