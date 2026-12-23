package app.lou.music;

import android.content.*;
import android.database.Cursor;
import android.database.sqlite.*;
import android.net.Uri;
import android.provider.MediaStore;
import android.provider.OpenableColumns;
import android.media.MediaMetadataRetriever;
import java.util.*;

public final class Library extends SQLiteOpenHelper {
    public Library(Context context) { super(context, "lou.sqlite", null, 3); setWriteAheadLoggingEnabled(true); }
    @Override public void onCreate(SQLiteDatabase db) {
        db.execSQL("CREATE TABLE tracks(uri TEXT PRIMARY KEY,title TEXT,artist TEXT,album TEXT,duration INTEGER,favorite INTEGER DEFAULT 0,downloaded INTEGER DEFAULT 0,scanned INTEGER DEFAULT 0,available INTEGER DEFAULT 1)");
        db.execSQL("CREATE TABLE playlists(id INTEGER PRIMARY KEY AUTOINCREMENT,name TEXT NOT NULL)");
        db.execSQL("CREATE TABLE members(playlist INTEGER,uri TEXT,position INTEGER,PRIMARY KEY(playlist,uri))");
    }
    @Override public void onUpgrade(SQLiteDatabase db, int oldVersion, int newVersion) {
        if(oldVersion<2) db.execSQL("ALTER TABLE tracks ADD COLUMN downloaded INTEGER DEFAULT 0");
        if(oldVersion<3) {
            db.execSQL("ALTER TABLE tracks ADD COLUMN scanned INTEGER DEFAULT 0");
            db.execSQL("ALTER TABLE tracks ADD COLUMN available INTEGER DEFAULT 1");
            db.execSQL("UPDATE tracks SET scanned=1 WHERE uri LIKE 'content://media/%/audio/media/%'");
        }
    }
    public void scan(Context context) {
        Uri base = MediaStore.Audio.Media.EXTERNAL_CONTENT_URI;
        String[] cols = {"_id","title","artist","album","duration","is_music","is_ringtone","is_notification","is_alarm",
            android.os.Build.VERSION.SDK_INT>=29 ? "relative_path" : "_data"};
        SQLiteDatabase db=getWritableDatabase();
        db.beginTransaction();
        try (Cursor c = queryAudio(context,base,cols)) {
            if (c == null) return;
            db.execSQL("UPDATE tracks SET available=0 WHERE scanned=1");
            while (c.moveToNext()) {
                String uri = ContentUris.withAppendedId(base, c.getLong(0)).toString();
                String path=c.getColumnCount()<=9 || c.isNull(9)?"":c.getString(9).toLowerCase(Locale.ROOT).replace('\\','/');
                boolean downloaded=path.contains("/download/") || path.startsWith("download/") ||
                    path.contains("/downloads/") || path.startsWith("downloads/");
                boolean musicFolder=path.contains("/music/") || path.startsWith("music/");
                if(c.getColumnCount()>9 && (c.getInt(6)!=0 || c.getInt(7)!=0 || c.getInt(8)!=0 ||
                    (c.getInt(5)==0 && !downloaded && !musicFolder))) continue;
                save(uri, c.getString(1), c.getString(2), c.getString(3), c.getLong(4));
                ContentValues flags=new ContentValues(); flags.put("downloaded",downloaded?1:0);
                flags.put("scanned",1); flags.put("available",1);
                db.update("tracks",flags,"uri=?",new String[]{uri});
            }
            db.setTransactionSuccessful();
        } catch (SecurityException ignored) {} finally { db.endTransaction(); }
    }
    private Cursor queryAudio(Context context,Uri base,String[] columns) {
        try { return context.getContentResolver().query(base,columns,null,null,"title COLLATE NOCASE"); }
        catch(IllegalArgumentException unsupportedColumns) {
            return context.getContentResolver().query(base,new String[]{"_id","title","artist","album","duration"},
                null,null,"title COLLATE NOCASE");
        }
    }
    public void importUri(Context context, Uri uri) {
        String title = "Audio", artist = "Artista desconocido", album = "Álbum desconocido";
        long duration = 0;
        try (Cursor c = context.getContentResolver().query(uri, new String[]{OpenableColumns.DISPLAY_NAME}, null, null, null)) {
            if (c != null && c.moveToFirst() && c.getString(0) != null) title = c.getString(0).replaceFirst("\\.[^.]+$", "");
        } catch (Exception ignored) {}
        MediaMetadataRetriever r = new MediaMetadataRetriever();
        try {
            r.setDataSource(context, uri);
            String t = r.extractMetadata(MediaMetadataRetriever.METADATA_KEY_TITLE);
            String a = r.extractMetadata(MediaMetadataRetriever.METADATA_KEY_ARTIST);
            String b = r.extractMetadata(MediaMetadataRetriever.METADATA_KEY_ALBUM);
            String d = r.extractMetadata(MediaMetadataRetriever.METADATA_KEY_DURATION);
            if (t != null) title = t; if (a != null) artist = a; if (b != null) album = b;
            if (d != null) duration = Long.parseLong(d);
        } catch (Exception ignored) {} finally { try { r.release(); } catch (Exception ignored) {} }
        save(uri.toString(), title, artist, album, duration);
    }
    private void save(String uri, String title, String artist, String album, long duration) {
        ContentValues v = new ContentValues();
        v.put("uri", uri); v.put("title", title == null ? "Audio" : title);
        v.put("artist", artist == null ? "Artista desconocido" : artist);
        v.put("album", album == null ? "Álbum desconocido" : album); v.put("duration", duration);
        SQLiteDatabase db = getWritableDatabase();
        if (db.insertWithOnConflict("tracks", null, v, SQLiteDatabase.CONFLICT_IGNORE) == -1) {
            v.remove("uri"); db.update("tracks", v, "uri=?", new String[]{uri});
        }
    }
    public List<Track> tracks(long playlist, boolean favorites, String query) {
        String sql = "SELECT t.uri,t.title,t.artist,t.album,t.duration,t.favorite FROM tracks t ";
        if (playlist > 0) sql += "JOIN members m ON m.uri=t.uri AND m.playlist=" + playlist + " ";
        sql += "WHERE t.available=1 AND (?=0 OR t.favorite=1) AND (t.title LIKE ? OR t.artist LIKE ? OR t.album LIKE ?) ORDER BY ";
        sql += playlist > 0 ? "m.position" : "t.title COLLATE NOCASE";
        String q = "%" + query + "%";
        List<Track> result = new ArrayList<>();
        try (Cursor c = getReadableDatabase().rawQuery(sql, new String[]{favorites ? "1" : "0",q,q,q})) {
            while (c.moveToNext()) result.add(new Track(c.getString(0),c.getString(1),c.getString(2),c.getString(3),c.getLong(4),c.getInt(5)!=0));
        }
        return result;
    }
    public void favorite(Track t) {
        ContentValues v = new ContentValues(); v.put("favorite", t.favorite ? 0 : 1);
        getWritableDatabase().update("tracks",v,"uri=?",new String[]{t.uri});
    }
    public long create(String name) {
        ContentValues v = new ContentValues(); v.put("name",name);
        return getWritableDatabase().insertOrThrow("playlists",null,v);
    }
    public List<Playlist> playlists() {
        List<Playlist> result = new ArrayList<>();
        try (Cursor c = getReadableDatabase().rawQuery("SELECT id,name FROM playlists ORDER BY id",null)) {
            while (c.moveToNext()) result.add(new Playlist(c.getLong(0),c.getString(1)));
        }
        return result;
    }
    public void add(long id, String uri) {
        ContentValues v = new ContentValues(); v.put("playlist",id); v.put("uri",uri);
        try (Cursor c = getReadableDatabase().rawQuery("SELECT COALESCE(MAX(position),-1)+1 FROM members WHERE playlist=?",new String[]{""+id})) {
            c.moveToFirst(); v.put("position",c.getInt(0));
        }
        getWritableDatabase().insertWithOnConflict("members",null,v,SQLiteDatabase.CONFLICT_IGNORE);
    }
    public void remove(long id, String uri) { getWritableDatabase().delete("members","playlist=? AND uri=?",new String[]{""+id,uri}); }
    public int count(long id) {
        try(Cursor c=getReadableDatabase().rawQuery("SELECT COUNT(*) FROM members m JOIN tracks t ON t.uri=m.uri WHERE m.playlist=? AND t.available=1",new String[]{""+id})) {
            return c.moveToFirst()?c.getInt(0):0;
        }
    }
    public void rename(long id,String name) {
        ContentValues v=new ContentValues(); v.put("name",name);
        getWritableDatabase().update("playlists",v,"id=?",new String[]{""+id});
    }
    public List<Track> downloads() {
        List<Track> result=new ArrayList<>();
        try(Cursor c=getReadableDatabase().rawQuery("SELECT uri,title,artist,album,duration,favorite FROM tracks WHERE downloaded=1 AND available=1 ORDER BY title COLLATE NOCASE",null)) {
            while(c.moveToNext()) result.add(new Track(c.getString(0),c.getString(1),c.getString(2),c.getString(3),c.getLong(4),c.getInt(5)!=0));
        }
        return result;
    }
    public void deletePlaylist(long id) {
        SQLiteDatabase db = getWritableDatabase(); db.beginTransaction();
        try { db.delete("members","playlist=?",new String[]{""+id}); db.delete("playlists","id=?",new String[]{""+id}); db.setTransactionSuccessful(); }
        finally { db.endTransaction(); }
    }
    public static final class Playlist {
        public final long id; public final String name;
        Playlist(long id, String name) { this.id=id; this.name=name; }
        @Override public String toString() { return name; }
    }
}
