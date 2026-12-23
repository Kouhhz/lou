-- Lou Music — modelo inicial de datos para PostgreSQL en Supabase.
-- Ejecutar una vez en un proyecto Supabase con Auth disponible.
-- No almacena archivos de audio ni rutas locales del dispositivo.
begin;

create schema if not exists lou;

create table lou.profiles (
    user_id uuid primary key references auth.users(id) on delete cascade,
    display_name text,
    created_at timestamptz not null default now(),
    updated_at timestamptz not null default now(),
    version bigint not null default 1 check (version > 0),
    deleted_at timestamptz
);

create table lou.tracks (
    user_id uuid not null references auth.users(id) on delete cascade,
    id uuid not null default gen_random_uuid(),
    title text not null check (length(trim(title)) > 0),
    artist text,
    album text,
    album_artist text,
    genre text,
    release_year integer check (release_year between 1 and 9999),
    track_number integer check (track_number > 0),
    duration_ms bigint check (duration_ms >= 0),
    fingerprint text,
    cover_url text,
    created_at timestamptz not null default now(),
    updated_at timestamptz not null default now(),
    version bigint not null default 1 check (version > 0),
    deleted_at timestamptz,
    primary key (user_id, id)
);

create table lou.playlists (
    user_id uuid not null references auth.users(id) on delete cascade,
    id uuid not null default gen_random_uuid(),
    name text not null check (length(trim(name)) > 0),
    description text,
    is_favorite boolean not null default false,
    created_at timestamptz not null default now(),
    updated_at timestamptz not null default now(),
    version bigint not null default 1 check (version > 0),
    deleted_at timestamptz,
    primary key (user_id, id)
);

create table lou.playlist_tracks (
    user_id uuid not null references auth.users(id) on delete cascade,
    playlist_id uuid not null,
    track_id uuid not null,
    position integer not null check (position >= 0),
    created_at timestamptz not null default now(),
    updated_at timestamptz not null default now(),
    version bigint not null default 1 check (version > 0),
    deleted_at timestamptz,
    primary key (user_id, playlist_id, track_id),
    foreign key (user_id, playlist_id)
        references lou.playlists(user_id, id) on delete cascade,
    foreign key (user_id, track_id)
        references lou.tracks(user_id, id) on delete cascade
);

create table lou.favorites (
    user_id uuid not null references auth.users(id) on delete cascade,
    track_id uuid not null,
    created_at timestamptz not null default now(),
    updated_at timestamptz not null default now(),
    version bigint not null default 1 check (version > 0),
    deleted_at timestamptz,
    primary key (user_id, track_id),
    foreign key (user_id, track_id)
        references lou.tracks(user_id, id) on delete cascade
);

create table lou.preferences (
    user_id uuid primary key references auth.users(id) on delete cascade,
    settings jsonb not null default '{}'::jsonb
        check (jsonb_typeof(settings) = 'object'),
    created_at timestamptz not null default now(),
    updated_at timestamptz not null default now(),
    version bigint not null default 1 check (version > 0),
    deleted_at timestamptz
);

create table lou.playback_history (
    user_id uuid not null references auth.users(id) on delete cascade,
    id uuid not null default gen_random_uuid(),
    track_id uuid not null,
    played_at timestamptz not null default now(),
    listened_ms bigint not null default 0 check (listened_ms >= 0),
    device_id uuid,
    created_at timestamptz not null default now(),
    updated_at timestamptz not null default now(),
    version bigint not null default 1 check (version > 0),
    deleted_at timestamptz,
    primary key (user_id, id),
    foreign key (user_id, track_id)
        references lou.tracks(user_id, id) on delete cascade
);

create index tracks_title_idx on lou.tracks(user_id, title);
create index tracks_artist_idx on lou.tracks(user_id, artist);
create index tracks_album_idx on lou.tracks(user_id, album);
create index tracks_fingerprint_idx on lou.tracks(user_id, fingerprint)
    where fingerprint is not null;
create index playlist_order_idx on lou.playlist_tracks(user_id, playlist_id, position);
create index playlist_track_ref_idx on lou.playlist_tracks(user_id, track_id);
create index history_date_idx on lou.playback_history(user_id, played_at desc);
create index history_track_idx on lou.playback_history(user_id, track_id);

-- Cada modificación incrementa la versión de la fila.
create function lou.touch_row() returns trigger
language plpgsql as $$
begin
    new.created_at := old.created_at;
    new.updated_at := clock_timestamp();
    new.version := old.version + 1;
    return new;
end;
$$;

do $$
declare
    table_name text;
begin
    foreach table_name in array array[
        'profiles', 'tracks', 'playlists', 'playlist_tracks',
        'favorites', 'preferences', 'playback_history'
    ] loop
        execute format(
            'create trigger touch_row before update on lou.%I
             for each row execute function lou.touch_row()', table_name);
        execute format(
            'create index %I on lou.%I (user_id, updated_at)',
            table_name || '_sync_idx', table_name);
    end loop;
end;
$$;

commit;
