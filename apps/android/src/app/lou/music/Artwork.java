package app.lou.music;

import android.content.Context;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.media.MediaMetadataRetriever;
import android.net.Uri;
import android.util.LruCache;
import android.view.Gravity;
import android.widget.*;
import java.util.concurrent.*;

public final class Artwork extends FrameLayout {
    private static final ExecutorService workers=Executors.newFixedThreadPool(2);
    private static final LruCache<String,Bitmap> cache=new LruCache<String,Bitmap>(8*1024*1024) {
        @Override protected int sizeOf(String key,Bitmap value) { return value.getByteCount(); }
    };
    private static final LruCache<String,Boolean> missing=new LruCache<>(512);
    public Artwork(Context context,int radius) {
        super(context);
        float d=context.getResources().getDisplayMetrics().density;
        GradientDrawable bg=new GradientDrawable(GradientDrawable.Orientation.TL_BR,new int[]{0xff351216,0xff151112});
        bg.setCornerRadius(radius*d); setBackground(bg); setClipToOutline(true);
        ImageView logo=new ImageView(context);
        logo.setImageResource(context.getResources().getIdentifier("lou","drawable",context.getPackageName()));
        int pad=Math.round(5*d); logo.setPadding(pad,pad,pad,pad);
        logo.setScaleType(ImageView.ScaleType.FIT_CENTER);
        addView(logo,new LayoutParams(-1,-1));
    }
    public void load(Track track) {
        Bitmap known=cache.get(track.uri);
        ImageView image=new ImageView(getContext()); image.setScaleType(ImageView.ScaleType.CENTER_CROP);
        addView(image,new LayoutParams(-1,-1));
        if(known!=null) { image.setImageBitmap(known); return; }
        if(missing.get(track.uri)!=null) return;
        Context app=getContext().getApplicationContext();
        workers.execute(()->{
            Bitmap result=null;
            MediaMetadataRetriever r=new MediaMetadataRetriever();
            try {
                r.setDataSource(app,Uri.parse(track.uri)); byte[] bytes=r.getEmbeddedPicture();
                if(bytes!=null && bytes.length<20*1024*1024) {
                    BitmapFactory.Options opt=new BitmapFactory.Options(); opt.inJustDecodeBounds=true;
                    BitmapFactory.decodeByteArray(bytes,0,bytes.length,opt); opt.inJustDecodeBounds=false; opt.inSampleSize=1;
                    while(opt.outWidth/opt.inSampleSize>512 || opt.outHeight/opt.inSampleSize>512) opt.inSampleSize*=2;
                    result=BitmapFactory.decodeByteArray(bytes,0,bytes.length,opt);
                }
            } catch(Exception ignored) {} finally { try { r.release(); } catch(Exception ignored) {} }
            if(result==null) { missing.put(track.uri,true); return; }
            cache.put(track.uri,result); Bitmap ready=result; image.post(()->image.setImageBitmap(ready));
        });
    }
}
