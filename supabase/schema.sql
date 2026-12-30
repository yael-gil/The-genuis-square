-- supabase/schema.sql
-- Run this once in Supabase -> SQL Editor -> New query -> Run
-- Creates persistent player tracking, global leaderboard, and full match history
-- with Row Level Security (RLS) enabled on all public tables.

-- 1. All registered players (owner dashboard view)
create table if not exists public.players (
    id bigint generated always as identity primary key,
    player_name text not null unique
        check (char_length(trim(player_name)) between 1 and 24),
    total_wins integer not null default 0
        check (total_wins >= 0),
    created_at timestamptz not null default now(),
    last_seen_at timestamptz not null default now()
);

-- 2. Global leaderboard aggregated per (player_name, difficulty)
create table if not exists public.leaderboard_scores (
    id bigint generated always as identity primary key,
    player_name text not null
        references public.players(player_name) on delete cascade,
    difficulty smallint not null
        check (difficulty between 0 and 4),
    wins integer not null default 1
        check (wins >= 1),
    best_time_sec numeric(8, 2) not null
        check (best_time_sec >= 1.0 and best_time_sec <= 86400.0),
    updated_at timestamptz not null default now(),
    unique (player_name, difficulty)
);

-- 3. Full history of every completed solve (solo & online)
create table if not exists public.match_history (
    id bigint generated always as identity primary key,
    player_name text not null
        references public.players(player_name) on delete cascade,
    difficulty smallint not null
        check (difficulty between 0 and 4),
    solve_time_sec numeric(8, 2) not null
        check (solve_time_sec >= 1.0 and solve_time_sec <= 86400.0),
    mode text not null default 'solo'
        check (mode in ('solo', 'online')),
    played_at timestamptz not null default now()
);

-- Performance indexes for instant global leaderboard and owner analytics queries
create index if not exists idx_leaderboard_diff_time
    on public.leaderboard_scores (difficulty, best_time_sec asc, wins desc);

create index if not exists idx_match_history_played_at
    on public.match_history (played_at desc);

create index if not exists idx_match_history_player
    on public.match_history (player_name, played_at desc);

-- Security: Enable Row Level Security on all exposed tables in public schema.
-- No public anon/authenticated policies are granted; all reads & writes are validated
-- through the trusted Node.js backend (relay-server) using the server-side Secret key.
alter table public.players enable row level security;
alter table public.leaderboard_scores enable row level security;
alter table public.match_history enable row level security;

-- Explicit grants for service_role (backend server only; anon/authenticated stay locked out)
grant select, insert, update, delete on table public.players to service_role;
grant select, insert, update, delete on table public.leaderboard_scores to service_role;
grant select, insert, update, delete on table public.match_history to service_role;
grant usage, select on all sequences in schema public to service_role;
