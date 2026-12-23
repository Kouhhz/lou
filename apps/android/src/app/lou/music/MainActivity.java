package app.lou.music;

import android.Manifest;
import android.app.*;
import android.content.*;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.*;
import android.content.res.ColorStateList;
import android.net.Uri;
import android.os.*;
import android.database.ContentObserver;
import android.provider.MediaStore;
import android.provider.Settings;
import android.view.*;
import android.widget.*;
import android.text.*;
import android.text.TextUtils;
import java.util.*;
import java.util.concurrent.*;

public final class MainActivity extends Activity implements PlaybackService.Listener {
    private static final int BG=0xff090909, PANEL=0xff151414, RED=0xfff0000c,
        TEXT=0xfff2f2f2, MUTED=0xffa3a3a3, LINE=0xff352326;
    private Library library;
    private PlaybackService player;
    private LinearLayout root, body, nav, mini;
    private ScrollView scroll;
    private EditText search;
    private GlyphView playlistGlyph;
    private String page="Inicio";
    private long playlist=0;
    private boolean rail, compactRail;
    private int limit=50;
    private final ExecutorService scanner=Executors.newSingleThreadExecutor();
    private boolean scanPending=false;
    private boolean scanAgain=false, observing=false;
    private final Handler libraryHandler=new Handler(Looper.getMainLooper());
    private final Runnable refreshLibrary=()->scanLibrary();
    private final ContentObserver mediaObserver=new ContentObserver(libraryHandler) {
        @Override public void onChange(boolean selfChange) {
            libraryHandler.removeCallbacks(refreshLibrary);
            libraryHandler.postDelayed(refreshLibrary,700);
        }
    };
    private final ServiceConnection connection=new ServiceConnection() {
        public void onServiceConnected(ComponentName n,IBinder b) {
            player=((PlaybackService.LocalBinder)b).service(); player.listener=MainActivity.this;
            updateMini(); render();
        }
        public void onServiceDisconnected(ComponentName n) { player=null; updateMini(); render(); }
    };
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        if(state!=null) { page=state.getString("page","Inicio"); playlist=state.getLong("playlist",0); }
        DiscordBridge.attach(this); library=new Library(this);
        getWindow().setStatusBarColor(BG); getWindow().setNavigationBarColor(BG);
        if(Build.VERSION.SDK_INT>=30) getWindow().setDecorFitsSystemWindows(false);
        int width=getResources().getConfiguration().screenWidthDp;
        int height=getResources().getConfiguration().screenHeightDp;
        rail=width>=720 || (width>=600 && width>height);
        compactRail=rail && height<540;
        root=rail?row():column(); root.setGravity(Gravity.TOP); root.setBackgroundColor(BG);
        root.setFocusableInTouchMode(true); root.requestFocus();
        if(Build.VERSION.SDK_INT>=30) root.setOnApplyWindowInsetsListener((v,insets)->{
            android.graphics.Insets i=insets.getInsets(WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout()|WindowInsets.Type.ime());
            v.setPadding(i.left,i.top,i.right,i.bottom); return insets;
        });
        setContentView(root);
        if(rail) {
            LinearLayout sidebar=column(); sidebar.setBackgroundColor(0xff101010);
            sidebar.addView(brand(),-1,dp(compactRail?54:72));
            nav=column(); sidebar.addView(nav,-1,-2);
            root.addView(sidebar,dp(compactRail?156:210),-1);
        }
        LinearLayout main=column();
        root.addView(main,rail?new LinearLayout.LayoutParams(0,-1,1):new LinearLayout.LayoutParams(-1,0,1));
        if(!rail) main.addView(mobileBrand(),-1,dp(58));
        FrameLayout searchBox=new FrameLayout(this);
        searchBox.setBackground(box(0xff141414,LINE,16));
        searchBox.addView(new GlyphView(this,"search",MUTED,20),new FrameLayout.LayoutParams(dp(44),-1,Gravity.LEFT));
        search=new EditText(this); search.setSingleLine(); search.setTextColor(TEXT); search.setHintTextColor(MUTED);
        search.setTextSize(14); search.setHint("Buscar en Lou..."); search.setBackgroundColor(Color.TRANSPARENT);
        search.setPadding(0,0,0,0);
        FrameLayout.LayoutParams field=new FrameLayout.LayoutParams(-1,-1); field.leftMargin=dp(44); field.rightMargin=dp(42);
        searchBox.addView(search,field);
        FrameLayout clear=iconButton("close",MUTED,20,"Limpiar búsqueda",()->search.setText(""));
        searchBox.addView(clear,new FrameLayout.LayoutParams(dp(42),-1,Gravity.RIGHT)); clear.setVisibility(View.GONE);
        LinearLayout.LayoutParams sp=new LinearLayout.LayoutParams(-1,dp(46)); sp.setMargins(dp(16),dp(4),dp(16),dp(8)); main.addView(searchBox,sp);
        scroll=new ScrollView(this); scroll.setFillViewport(true); scroll.setVerticalScrollBarEnabled(false);
        body=column(); body.setPadding(dp(16),dp(12),dp(16),dp(20)); scroll.addView(body);
        main.addView(scroll,new LinearLayout.LayoutParams(-1,0,1));
        mini=column(); main.addView(mini,-1,-2);
        if(!rail) { nav=row(); main.addView(nav,-1,dp(66)); }
        search.addTextChangedListener(new TextWatcher() {
            public void beforeTextChanged(CharSequence s,int st,int c,int a) {}
            public void onTextChanged(CharSequence s,int st,int before,int count) {
                clear.setVisibility(s.length()>0?View.VISIBLE:View.GONE); limit=50; render();
            }
            public void afterTextChanged(Editable e) {}
        });
        if(state!=null) search.setText(state.getString("query",""));
        bindService(new Intent(this,PlaybackService.class),connection,BIND_AUTO_CREATE);
        updateNav(); render(); updateMini();
        if(state==null && !hasMusicPermission() && !getSharedPreferences("onboarding",MODE_PRIVATE).getBoolean("asked",false)) {
            root.post(()->{
                if(isFinishing() || isDestroyed()) return;
                getSharedPreferences("onboarding",MODE_PRIVATE).edit().putBoolean("asked",true).apply();
                requestMusic();
            });
        }
    }
    @Override protected void onSaveInstanceState(Bundle out) {
        super.onSaveInstanceState(out); out.putString("page",page); out.putLong("playlist",playlist);
        out.putString("query",search.getText().toString());
    }
    private void scanLibrary() {
        if(!hasMusicPermission()) return;
        if(scanPending) { scanAgain=true; return; }
        scanPending=true;
        Context app=getApplicationContext();
        scanner.execute(()->{
            try { library.scan(app); } catch(Exception ignored) {}
            runOnUiThread(()->{
                scanPending=false;
                if(!isFinishing()&&!isDestroyed()) {
                    if(!page.equals("Ajustes")) render();
                    updateMini();
                    if(scanAgain) { scanAgain=false; scanLibrary(); }
                }
            });
        });
    }
    private String musicPermission() {
        return Build.VERSION.SDK_INT>=33?Manifest.permission.READ_MEDIA_AUDIO:Manifest.permission.READ_EXTERNAL_STORAGE;
    }
    private boolean hasMusicPermission() { return checkSelfPermission(musicPermission())==PackageManager.PERMISSION_GRANTED; }
    private void observeMusic() {
        if(observing || !hasMusicPermission()) return;
        try {
            getContentResolver().registerContentObserver(MediaStore.Audio.Media.EXTERNAL_CONTENT_URI,true,mediaObserver);
            observing=true;
        } catch(SecurityException ignored) {}
    }
    @Override protected void onResume() {
        super.onResume();
        if(library!=null) { observeMusic(); scanLibrary(); render(); updateMini(); }
    }
    @Override protected void onDestroy() {
        if(player!=null) player.listener=null;
        if(observing) getContentResolver().unregisterContentObserver(mediaObserver);
        libraryHandler.removeCallbacksAndMessages(null);
        unbindService(connection); progressHandler.removeCallbacks(progressTick);
        scanner.execute(()->library.close()); scanner.shutdown(); super.onDestroy();
    }
    private int dp(float v) { return Math.round(v*getResources().getDisplayMetrics().density); }
    private LinearLayout column() { LinearLayout v=new LinearLayout(this); v.setOrientation(LinearLayout.VERTICAL); return v; }
    private LinearLayout row() { LinearLayout v=new LinearLayout(this); v.setGravity(Gravity.CENTER_VERTICAL); return v; }
    private TextView label(String s,int size,int color) {
        TextView v=new TextView(this); v.setText(s); v.setTextSize(size); v.setTextColor(color); return v;
    }
    private GradientDrawable box(int color,int border,int radius) {
        GradientDrawable b=new GradientDrawable(); b.setColor(color); b.setCornerRadius(dp(radius)); b.setStroke(dp(1),border); return b;
    }
    private RippleDrawable ripple(int color,int border,int radius) {
        return new RippleDrawable(ColorStateList.valueOf(0x33ffffff),box(color,border,radius),null);
    }
    private void gap(LinearLayout parent,int height) { parent.addView(new View(this),1,dp(height)); }
    private TextView action(String title,Runnable run) { return action(title,false,run); }
    private TextView action(String title,boolean primary,Runnable run) {
        TextView v=label(title,14,primary?Color.WHITE:TEXT); v.setGravity(Gravity.CENTER);
        v.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));
        v.setPadding(dp(14),0,dp(14),0); v.setMinHeight(dp(42));
        v.setBackground(ripple(primary?0xffc9000b:PANEL,primary?0xffe81924:LINE,12));
        v.setOnClickListener(w->run.run()); return v;
    }
    private FrameLayout iconButton(String icon,int color,int size,String description,Runnable run) {
        FrameLayout f=new FrameLayout(this); f.setBackground(ripple(Color.TRANSPARENT,Color.TRANSPARENT,24));
        f.addView(new GlyphView(this,icon,color,size),new FrameLayout.LayoutParams(-1,-1));
        f.setContentDescription(description); f.setOnClickListener(v->run.run()); return f;
    }
    private LinearLayout brand() {
        LinearLayout b=row(); b.setPadding(dp(16),0,dp(16),0);
        ImageView logo=new ImageView(this); logo.setImageResource(getResources().getIdentifier("lou","drawable",getPackageName()));
        b.addView(logo,dp(38),dp(38));
        b.addView(new WordmarkView(this),dp(56),dp(32)); return b;
    }
    private LinearLayout mobileBrand() {
        LinearLayout b=brand();
        b.addView(new View(this),new LinearLayout.LayoutParams(0,1,1));
        b.addView(iconButton("settings",MUTED,23,"Ajustes",()->go("Ajustes",0)),dp(44),dp(44));
        return b;
    }
    private void go(String p,long id) {
        page=p; playlist=id; limit=50; search.clearFocus();
        if(search.length()>0) search.setText("");
        updateNav(); render(); scroll.post(()->scroll.scrollTo(0,0));
    }
    private void updateNav() {
        nav.removeAllViews(); nav.setBackgroundColor(rail?0xff101010:0xff121111);
        String[] pages=rail?new String[]{"Inicio","Explorar","Biblioteca","Descargas","Playlists","Favoritos","Ajustes"}
                           :new String[]{"Inicio","Explorar","Biblioteca","Descargas"};
        String[] icons=rail?new String[]{"home","search","library","download","playlist","heart","settings"}
                           :new String[]{"home","search","library","download"};
        for(int i=0;i<pages.length;i++) {
            final String p=pages[i]; boolean active=page.equals(p);
            LinearLayout item=rail?row():column(); item.setGravity(rail?Gravity.CENTER_VERTICAL:Gravity.CENTER);
            item.setBackground(ripple(active?0xff290e11:Color.TRANSPARENT,Color.TRANSPARENT,12));
            GlyphView icon=new GlyphView(this,icons[i],active?RED:MUTED,22);
            item.addView(icon,dp(rail?42:28),dp(rail?42:26));
            TextView text=label(p,rail?15:11,active?TEXT:MUTED); text.setGravity(Gravity.CENTER);
            text.setSingleLine(); text.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));
            item.addView(text);
            item.setSelected(active); item.setOnClickListener(v->go(p,0));
            if(rail) { LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,dp(compactRail?42:52)); lp.setMargins(dp(8),dp(compactRail?1:3),dp(8),dp(compactRail?1:3)); nav.addView(item,lp); }
            else nav.addView(item,new LinearLayout.LayoutParams(0,-1,1));
        }
    }
    private void heading(String title,String kicker) {
        if(kicker!=null) { TextView k=label(kicker,11,RED); k.setLetterSpacing(.16f); k.setTypeface(Typeface.DEFAULT_BOLD); body.addView(k); gap(body,4); }
        TextView h=label(title,28,TEXT); h.setTypeface(Typeface.DEFAULT_BOLD); body.addView(h); gap(body,16);
    }
    private void section(String title,String button,Runnable run) {
        LinearLayout r=row(); View marker=new View(this); marker.setBackground(box(RED,RED,2)); r.addView(marker,dp(3),dp(19));
        TextView h=label("  "+title,20,TEXT); h.setTypeface(Typeface.DEFAULT_BOLD);
        r.addView(h,new LinearLayout.LayoutParams(0,-2,1));
        if(button!=null) { TextView b=label(button,13,RED); b.setPadding(dp(8),dp(8),0,dp(8)); b.setOnClickListener(v->run.run()); r.addView(b); }
        body.addView(r); gap(body,8);
    }
    private void render() {
        if(body==null || library==null || search==null) return;
        body.removeAllViews(); playlistGlyph=null;
        String query=search.getText().toString().trim();
        if(!query.isEmpty()) { heading("Resultados","BÚSQUEDA"); trackRows(library.tracks(0,false,query)); return; }
        if(page.equals("Ajustes")) { heading("Ajustes","LOU MUSIC"); settings(); return; }
        if(page.equals("Inicio")) { home(); return; }
        if(page.equals("Playlists") && playlist==0) {
            heading("Tus playlists","COLECCIÓN");
            body.addView(action("+  Crear playlist",true,()->createPlaylist()),-1,dp(44)); gap(body,16);
            playlistGrid(library.playlists()); return;
        }
        if(playlist>0) {
            String name="Playlist";
            for(Library.Playlist p:library.playlists()) if(p.id==playlist) name=p.name;
            heading(name,"PLAYLIST");
            List<Track> tracks=library.tracks(playlist,false,"");
            LinearLayout controls=row();
            FrameLayout play=iconButton("play",Color.WHITE,22,"Reproducir aleatoriamente",()->{if(player!=null) player.togglePlaylist(playlist,tracks);});
            play.setBackground(ripple(0xffc9000b,RED,24)); controls.addView(play,dp(48),dp(48));
            playlistGlyph=(GlyphView)play.getChildAt(0); updatePlaylistButton();
            controls.addView(action("+  Música",()->pickForPlaylist()));
            controls.addView(iconButton("more",MUTED,22,"Opciones de playlist",()->confirmDeletePlaylist()),dp(44),dp(44));
            body.addView(controls); gap(body,14); trackRows(tracks); return;
        }
        if(page.equals("Biblioteca")) {
            heading("Tu biblioteca","COLECCIÓN LOCAL");
            LinearLayout controls=row();
            controls.addView(action("+  Elegir archivos",true,()->openFiles()));
            controls.addView(action("Favoritos",()->go("Favoritos",0)));
            body.addView(controls); gap(body,16);
            if(!hasMusicPermission()) {
                body.addView(action("Permitir acceso a música",()->requestMusic())); gap(body,8);
                body.addView(action("Abrir ajustes de permisos",()->startActivity(new Intent(
                    Settings.ACTION_APPLICATION_DETAILS_SETTINGS,Uri.parse("package:"+getPackageName())))));
                gap(body,12);
            }
            trackRows(library.tracks(0,false,"")); return;
        }
        if(page.equals("Descargas")) {
            heading("Descargas","AUDIO DEL DISPOSITIVO");
            List<Track> downloads=library.downloads();
            if(downloads.isEmpty()) body.addView(label("No hay audio detectado en la carpeta Descargas.",15,MUTED));
            else trackRows(downloads);
            return;
        }
        if(page.equals("Explorar")) {
            heading("Explorar","TU COLECCIÓN");
            List<Track> tracks=library.tracks(0,false,"");
            LinkedHashSet<String> artists=new LinkedHashSet<>(), albums=new LinkedHashSet<>();
            for(Track t:tracks) { if(t.artist!=null) artists.add(t.artist); if(t.album!=null) albums.add(t.album); }
            section("Artistas",null,null);
            if(artists.isEmpty()) body.addView(label("Los artistas de tu biblioteca aparecerán aquí.",14,MUTED));
            for(String artist:artists) { body.addView(action(artist,()->search.setText(artist))); gap(body,6); }
            gap(body,12); section("Álbumes",null,null);
            if(albums.isEmpty()) body.addView(label("Los álbumes de tu biblioteca aparecerán aquí.",14,MUTED));
            for(String album:albums) { body.addView(action(album,()->search.setText(album))); gap(body,6); }
            return;
        }
        heading("Favoritos","COLECCIÓN");
        trackRows(library.tracks(0,true,""));
    }
    private void home() {
        int width=getResources().getConfiguration().screenWidthDp-(rail?(compactRail?156:210):0)-32;
        int bannerHeight=Math.max(154,Math.min(245,Math.round(width*.60f)));
        FrameLayout banner=new FrameLayout(this);
        banner.setBackground(box(0xff100a0b,0xff4a151a,16)); banner.setClipToOutline(true);
        banner.addView(new WaveArt(this),new FrameLayout.LayoutParams(-1,-1));
        LinearLayout lockup=column(); lockup.setGravity(Gravity.CENTER);
        LinearLayout mark=row(); mark.setGravity(Gravity.CENTER);
        ImageView logo=new ImageView(this);
        logo.setImageResource(getResources().getIdentifier("lou","drawable",getPackageName()));
        int markSize=Math.min(112,Math.max(72,Math.round(bannerHeight*.54f)));
        mark.addView(logo,dp(markSize),dp(markSize));
        mark.addView(new WordmarkView(this),dp(Math.round(markSize*1.12f)),dp(Math.round(markSize*.70f)));
        lockup.addView(mark);
        TextView tagline=label("TU MÚSICA, A TU MANERA.",10,0xffdddddd);
        tagline.setLetterSpacing(.20f); tagline.setGravity(Gravity.CENTER);
        lockup.addView(tagline); gap(lockup,8);
        banner.addView(lockup,new FrameLayout.LayoutParams(-1,-1,Gravity.CENTER));
        body.addView(banner,-1,dp(bannerHeight)); gap(body,14);
        section("Tus playlists","Ver todo  →",()->go("Playlists",0));
        List<Library.Playlist> ps=library.playlists();
        if(ps.isEmpty()) body.addView(action("+  Crear tu primera playlist",()->createPlaylist()));
        else for(int i=0;i<Math.min(5,ps.size());i++) {
            Library.Playlist p=ps.get(i);
            LinearLayout item=row(); item.setPadding(dp(7),dp(5),dp(4),dp(5));
            item.setBackground(ripple(PANEL,LINE,10));
            ImageView art=playlistArt(p); item.addView(art,dp(48),dp(48));
            LinearLayout info=column(); info.setPadding(dp(12),0,0,0);
            TextView name=label(p.name,15,TEXT); name.setTypeface(Typeface.DEFAULT_BOLD); name.setSingleLine();
            info.addView(name); info.addView(label(library.count(p.id)+" canciones",12,MUTED));
            item.addView(info,new LinearLayout.LayoutParams(0,-2,1));
            FrameLayout more=iconButton("more",MUTED,20,"Opciones de playlist",()->{});
            more.setOnClickListener(v->playlistOptions(v,p)); item.addView(more,dp(42),dp(44));
            item.setOnClickListener(v->go("Playlists",p.id)); body.addView(item); gap(body,6);
        }
        gap(body,14); section("Tu biblioteca","Ver todo  →",()->go("Biblioteca",0));
        List<Track> tracks=library.tracks(0,false,"");
        if(tracks.isEmpty()) {
            body.addView(label(hasMusicPermission()?"No se encontraron canciones en el dispositivo.":
                "Permite el acceso a música para mostrar tus canciones.",14,MUTED));
            gap(body,8);
            if(!hasMusicPermission()) body.addView(action("Permitir acceso a música",()->requestMusic()));
            else body.addView(action("Elegir archivos",()->openFiles()));
        } else trackRows(tracks.subList(0,Math.min(5,tracks.size())));
    }
    private ImageView playlistArt(Library.Playlist p) {
        ImageView art=new ImageView(this); art.setScaleType(ImageView.ScaleType.CENTER_CROP);
        art.setBackground(box(PANEL,LINE,8)); art.setClipToOutline(true);
        String[] names={"art_favoritas","art_rap","art_chill","art_gaming","art_mejores"};
        art.setImageResource(getResources().getIdentifier(names[(int)((p.id-1)%names.length)],"drawable",getPackageName()));
        return art;
    }
    private void playlistOptions(View anchor,Library.Playlist p) {
        PopupMenu menu=new PopupMenu(this,anchor);
        menu.getMenu().add("Abrir playlist"); menu.getMenu().add("Reproducir aleatoriamente");
        menu.getMenu().add("Renombrar"); menu.getMenu().add("Eliminar playlist");
        menu.setOnMenuItemClickListener(item->{
            String name=item.getTitle().toString();
            if(name.equals("Abrir playlist")) go("Playlists",p.id);
            else if(name.equals("Reproducir aleatoriamente")) {
                if(player!=null) player.togglePlaylist(p.id,library.tracks(p.id,false,""));
            } else if(name.equals("Renombrar")) {
                EditText field=new EditText(this); field.setText(p.name); field.setSelectAllOnFocus(true);
                new AlertDialog.Builder(this).setTitle("Renombrar playlist").setView(field).setNegativeButton("Cancelar",null)
                    .setPositiveButton("Guardar",(d,w)->{String n=field.getText().toString().trim(); if(!n.isEmpty()) { library.rename(p.id,n); render(); }}).show();
            } else new AlertDialog.Builder(this).setMessage("¿Eliminar la playlist «"+p.name+"»?")
                .setNegativeButton("Cancelar",null).setPositiveButton("Eliminar",(d,w)->{library.deletePlaylist(p.id); render();}).show();
            return true;
        }); menu.show();
    }
    private View playlistCard(Library.Playlist p,int width) {
        LinearLayout card=column(); card.setBackground(ripple(PANEL,LINE,12)); card.setClipToOutline(true);
        ImageView art=playlistArt(p);
        card.addView(art,-1,dp(width<180?82:110));
        TextView title=label(p.name,15,TEXT); title.setTypeface(Typeface.DEFAULT_BOLD); title.setSingleLine(); title.setEllipsize(TextUtils.TruncateAt.END);
        title.setPadding(dp(10),dp(8),dp(10),dp(9)); card.addView(title);
        card.setOnClickListener(v->go("Playlists",p.id)); return card;
    }
    private void playlistStrip(List<Library.Playlist> ps) {
        HorizontalScrollView strip=new HorizontalScrollView(this); strip.setHorizontalScrollBarEnabled(false);
        LinearLayout line=row(); for(Library.Playlist p:ps) {
            line.addView(playlistCard(p,150),dp(150),-2); line.addView(new View(this),dp(10),1);
        }
        strip.addView(line); body.addView(strip);
    }
    private void playlistGrid(List<Library.Playlist> ps) {
        int cols=rail?3:2;
        for(int i=0;i<ps.size();i+=cols) {
            LinearLayout line=row();
            for(int j=0;j<cols;j++) {
                if(j>0) line.addView(new View(this),dp(10),1);
                View card=i+j<ps.size()?playlistCard(ps.get(i+j),150):new View(this);
                line.addView(card,new LinearLayout.LayoutParams(0,-2,1));
            }
            body.addView(line); gap(body,10);
        }
    }
    private void trackRows(List<Track> tracks) {
        if(tracks.isEmpty()) { body.addView(label("No hay canciones aquí todavía.",15,MUTED)); return; }
        for(int i=0;i<Math.min(limit,tracks.size());i++) {
            Track t=tracks.get(i); final int at=i;
            LinearLayout item=row(); item.setPadding(dp(8),dp(7),dp(4),dp(7)); item.setBackground(ripple(PANEL,LINE,12));
            Artwork art=new Artwork(this,8); art.load(t); item.addView(art,dp(46),dp(46));
            LinearLayout info=column(); info.setPadding(dp(10),0,dp(4),0);
            TextView name=label(t.title,15,TEXT); name.setSingleLine(); name.setEllipsize(TextUtils.TruncateAt.END);
            TextView artist=label(t.artist,12,MUTED); artist.setSingleLine(); artist.setEllipsize(TextUtils.TruncateAt.END);
            info.addView(name); info.addView(artist); item.addView(info,new LinearLayout.LayoutParams(0,-2,1));
            FrameLayout more=iconButton("more",MUTED,21,"Opciones",()->{});
            more.setOnClickListener(v->options(v,t)); item.addView(more,dp(42),dp(44));
            item.setOnClickListener(v->play(tracks,at,false)); body.addView(item); gap(body,6);
        }
        if(tracks.size()>limit) body.addView(action("Mostrar más",()->{limit+=50; render();}));
    }
    private void confirmDeletePlaylist() {
        new AlertDialog.Builder(this).setMessage("¿Eliminar esta playlist?")
            .setNegativeButton("Cancelar",null).setPositiveButton("Eliminar",(d,w)->{library.deletePlaylist(playlist); go("Playlists",0);}).show();
    }
    private void play(List<Track> tracks,int at,boolean shuffle) {
        if(player!=null && !tracks.isEmpty()) player.play(tracks,at,shuffle);
    }
    private void options(View anchor,Track t) {
        PopupMenu m=new PopupMenu(this,anchor);
        m.getMenu().add(t.favorite?"Quitar de favoritos":"Añadir a favoritos");
        m.getMenu().add("Añadir a playlist");
        if(playlist>0) m.getMenu().add("Quitar de playlist");
        m.setOnMenuItemClickListener(item->{
            String s=item.getTitle().toString();
            if(s.contains("favoritos")) { library.favorite(t); render(); }
            else if(s.equals("Añadir a playlist")) choosePlaylist(t);
            else { library.remove(playlist,t.uri); render(); }
            return true;
        }); m.show();
    }
    private void createPlaylist() {
        EditText field=new EditText(this); field.setHint("Nombre");
        new AlertDialog.Builder(this).setTitle("Crear playlist").setView(field).setNegativeButton("Cancelar",null)
            .setPositiveButton("Crear",(d,w)->{String s=field.getText().toString().trim(); if (!s.isEmpty()) {library.create(s); render();}}).show();
    }
    private void choosePlaylist(Track t) {
        List<Library.Playlist> ps=library.playlists();
        if (ps.isEmpty()) { Toast.makeText(this,"Crea una playlist primero",Toast.LENGTH_SHORT).show(); return; }
        String[] names=new String[ps.size()]; for(int i=0;i<ps.size();i++) names[i]=ps.get(i).name;
        new AlertDialog.Builder(this).setTitle("Añadir a playlist").setItems(names,(d,w)->library.add(ps.get(w).id,t.uri)).show();
    }
    private void pickForPlaylist() {
        List<Track> ts=library.tracks(0,false,""); String[] names=new String[ts.size()]; boolean[] checked=new boolean[ts.size()];
        Set<String> existing=new HashSet<>(); for (Track t:library.tracks(playlist,false,"")) existing.add(t.uri);
        for(int i=0;i<ts.size();i++) {names[i]=ts.get(i).title+" · "+ts.get(i).artist; checked[i]=existing.contains(ts.get(i).uri);}
        new AlertDialog.Builder(this).setTitle("Añadir música").setMultiChoiceItems(names,checked,(d,w,b)->checked[w]=b)
            .setNegativeButton("Cancelar",null).setPositiveButton("Guardar",(d,w)->{
                for(int i=0;i<ts.size();i++) if(checked[i]&&!existing.contains(ts.get(i).uri)) library.add(playlist,ts.get(i).uri);
                render();
            }).show();
    }
    private void requestMusic() {
        String perm=musicPermission();
        if (checkSelfPermission(perm)!=PackageManager.PERMISSION_GRANTED) requestPermissions(new String[]{perm},10);
        else { scanLibrary(); render(); }
    }
    @Override public void onRequestPermissionsResult(int code,String[] permissions,int[] results) {
        super.onRequestPermissionsResult(code,permissions,results);
        if(code==10) { observeMusic(); scanLibrary(); render(); updateMini(); }
    }
    private void openFiles() {
        Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("audio/*").addCategory(Intent.CATEGORY_OPENABLE)
            .putExtra(Intent.EXTRA_ALLOW_MULTIPLE,true).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION|Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
        startActivityForResult(i,11);
    }
    @Override protected void onActivityResult(int code,int result,Intent data) {
        super.onActivityResult(code,result,data);
        if(code!=11 || result!=RESULT_OK || data==null) return;
        List<Uri> uris=new ArrayList<>();
        if(data.getClipData()!=null) for(int i=0;i<data.getClipData().getItemCount();i++) uris.add(data.getClipData().getItemAt(i).getUri());
        else if(data.getData()!=null) uris.add(data.getData());
        for(Uri uri:uris) {
            try {getContentResolver().takePersistableUriPermission(uri,Intent.FLAG_GRANT_READ_URI_PERMISSION);} catch(Exception ignored) {}
            library.importUri(this,uri);
        }
        go("Biblioteca",0);
    }
    private void settings() {
        section("Discord Rich Presence",null,null);
        body.addView(label(DiscordBridge.available()?"SDK de Discord disponible":"Esta compilación no incluye el SDK de Discord.",14,MUTED));
        gap(body,10);
        EditText id=new EditText(this); id.setSingleLine(); id.setHint("Application ID"); id.setTextColor(TEXT); id.setHintTextColor(MUTED);
        id.setPadding(dp(12),0,dp(12),0); id.setBackground(box(PANEL,LINE,12));
        SharedPreferences prefs=getSharedPreferences("discord",MODE_PRIVATE); id.setText(prefs.getString("id","")); body.addView(id,-1,dp(48));
        gap(body,8);
        Switch enabled=new Switch(this); enabled.setText("Compartir actividad"); enabled.setTextColor(TEXT);
        enabled.setChecked(prefs.getBoolean("enabled",false)); enabled.setEnabled(DiscordBridge.available()); body.addView(enabled);
        gap(body,10); body.addView(action("Guardar",true,()->{
            String value=id.getText().toString().trim();
            if(enabled.isChecked() && !value.matches("[0-9]{1,20}")) { id.setError("Introduce el Application ID"); return; }
            prefs.edit().putString("id",value).putBoolean("enabled",enabled.isChecked()).apply();
            if(player!=null) player.refreshDiscord();
            Toast.makeText(this,"Configuración guardada",Toast.LENGTH_SHORT).show();
        }));
        gap(body,24); section("Biblioteca",null,null);
        body.addView(action("Elegir archivos de audio",()->openFiles())); gap(body,8);
        body.addView(action("Actualizar biblioteca del dispositivo",()->requestMusic()));
    }
    private void updatePlaylistButton() {
        if(playlistGlyph!=null) playlistGlyph.setGlyph(player!=null && player.activePlaylist==playlist && player.playing()?"pause":"play");
    }
    private final Handler progressHandler=new Handler(Looper.getMainLooper());
    private final Runnable progressTick=new Runnable() {
        public void run() { updateProgress(); progressHandler.postDelayed(this,1000); }
    };
    private ProgressBar progress;
    private SeekBar expandedSeek;
    private AlertDialog expandedDialog;
    private GlyphView expandedGlyph;
    private TextView expandedTime;
    private String expandedUri;
    @Override protected void onPause() { progressHandler.removeCallbacks(progressTick); super.onPause(); }
    @Override public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if(focus && progressHandler!=null) { progressHandler.removeCallbacks(progressTick); progressHandler.post(progressTick); }
    }
    private String time(long ms) { long s=Math.max(0,ms/1000); return String.format(Locale.ROOT,"%d:%02d",s/60,s%60); }
    private void updateProgress() {
        Track t=player==null?null:player.current();
        if(t==null) return;
        long pos=player.position();
        if(progress!=null) { progress.setMax((int)Math.max(1,t.duration)); progress.setProgress((int)pos); }
        if(expandedSeek!=null && !expandedSeek.isPressed()) expandedSeek.setProgress((int)pos);
        if(expandedTime!=null) expandedTime.setText(time(pos)+" / "+time(t.duration));
    }
    @Override public void changed() {
        updateMini(); updatePlaylistButton();
        if(expandedDialog!=null) {
            Track t=player==null?null:player.current();
            if(t==null || !t.uri.equals(expandedUri)) expandedDialog.dismiss();
            else if(expandedGlyph!=null) expandedGlyph.setGlyph(player.playing()?"pause":"play");
        }
        if(page.equals("Inicio") && search!=null && search.length()==0) render();
    }
    private void showQueue() {
        if(player==null) return;
        List<Track> queue=player.queueSnapshot();
        boolean started=!queue.isEmpty();
        if(!started) queue=library.tracks(0,false,"");
        if(queue.isEmpty()) { Toast.makeText(this,"La cola está vacía",Toast.LENGTH_SHORT).show(); return; }
        final List<Track> items=queue;
        String[] names=new String[items.size()];
        for(int i=0;i<items.size();i++) names[i]=items.get(i).title+" · "+items.get(i).artist;
        new AlertDialog.Builder(this).setTitle("Cola de reproducción").setItems(names,(d,w)->{
            if(started) player.jumpTo(w); else player.play(items,w,false);
        }).setNegativeButton("Cerrar",null).show();
    }
    private void updateMini() {
        if(mini==null) return;
        mini.removeAllViews(); progress=null;
        if(player==null) return;
        List<Track> available=null;
        Track selected=player.current();
        if(selected==null) {
            available=library.tracks(0,false,"");
            if(available.isEmpty()) return;
            selected=available.get(0);
        }
        final Track track=selected;
        final List<Track> initial=available;
        LinearLayout card=column(); card.setBackground(box(0xff170e10,0xff542028,12)); card.setClipToOutline(true);
        LinearLayout.LayoutParams cardParams=new LinearLayout.LayoutParams(-1,-2);
        cardParams.setMargins(dp(12),dp(3),dp(12),dp(5)); mini.addView(card,cardParams);
        LinearLayout r=row(); r.setPadding(dp(7),dp(5),dp(4),dp(5));
        Artwork art=new Artwork(this,8); art.load(track); r.addView(art,dp(42),dp(42));
        LinearLayout info=column(); info.setPadding(dp(10),0,dp(4),0);
        TextView name=label(track.title,15,TEXT); name.setSingleLine(); name.setEllipsize(TextUtils.TruncateAt.END);
        TextView artist=label(track.artist,12,MUTED); artist.setSingleLine(); artist.setEllipsize(TextUtils.TruncateAt.END);
        info.addView(name); info.addView(artist); r.addView(info,new LinearLayout.LayoutParams(0,-2,1));
        FrameLayout toggle=iconButton(player.playing()?"pause":"play",TEXT,22,"Reproducir o pausar",()->{
            if(initial!=null) player.play(initial,0,false); else player.toggle();
        });
        r.addView(toggle,dp(44),dp(44));
        r.addView(iconButton("playlist",MUTED,22,"Cola de reproducción",()->showQueue()),dp(42),dp(44));
        r.setOnClickListener(v->{
            if(initial!=null) player.play(initial,0,false);
            expandedPlayer();
        });
        card.addView(r);
        progress=new ProgressBar(this,null,android.R.attr.progressBarStyleHorizontal);
        progress.setProgressTintList(ColorStateList.valueOf(RED)); progress.setProgressBackgroundTintList(ColorStateList.valueOf(LINE));
        card.addView(progress,-1,dp(3)); updateProgress();
    }
    private void expandedPlayer() {
        Track t=player==null?null:player.current(); if(t==null) return;
        LinearLayout content=column(); content.setGravity(Gravity.CENTER_HORIZONTAL); content.setPadding(dp(20),dp(16),dp(20),dp(12));
        Artwork art=new Artwork(this,16); art.load(t); content.addView(art,dp(180),dp(180)); gap(content,14);
        TextView title=label(t.title,22,TEXT); title.setGravity(Gravity.CENTER); title.setTypeface(Typeface.DEFAULT_BOLD); content.addView(title);
        content.addView(label(t.artist,15,MUTED)); gap(content,10);
        expandedSeek=new SeekBar(this); expandedSeek.setMax((int)Math.max(1,t.duration)); expandedSeek.setProgress((int)player.position());
        expandedSeek.setProgressTintList(ColorStateList.valueOf(RED)); expandedSeek.setThumbTintList(ColorStateList.valueOf(RED));
        expandedSeek.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            public void onProgressChanged(SeekBar s,int p,boolean user) {}
            public void onStartTrackingTouch(SeekBar s) {}
            public void onStopTrackingTouch(SeekBar s) { if(player!=null) player.seek(s.getProgress()); }
        });
        content.addView(expandedSeek,-1,dp(40));
        expandedTime=label(time(player.position())+" / "+time(t.duration),12,MUTED); content.addView(expandedTime);
        LinearLayout controls=row(); controls.setGravity(Gravity.CENTER);
        controls.addView(iconButton("prev",TEXT,24,"Anterior",()->{player.previous();}),dp(48),dp(48));
        FrameLayout toggle=iconButton(player.playing()?"pause":"play",Color.WHITE,24,"Reproducir o pausar",()->player.toggle());
        expandedGlyph=(GlyphView)toggle.getChildAt(0);
        toggle.setBackground(ripple(0xffc9000b,RED,28)); controls.addView(toggle,dp(56),dp(56));
        controls.addView(iconButton("next",TEXT,24,"Siguiente",()->player.next()),dp(48),dp(48)); content.addView(controls);
        ScrollView dialogScroll=new ScrollView(this); dialogScroll.addView(content);
        expandedUri=t.uri;
        expandedDialog=new AlertDialog.Builder(this).setView(dialogScroll).setNegativeButton("Cerrar",null).create();
        expandedDialog.setOnDismissListener(d->{expandedSeek=null; expandedDialog=null; expandedGlyph=null; expandedTime=null;});
        expandedDialog.show();
    }
}
