-- Apply manually in the project's Supabase SQL editor.
-- If you previously created an older schema with dht_* columns, run:
--   DROP TABLE IF EXISTS public.samples;
-- before executing this script.
CREATE TABLE IF NOT EXISTS public.samples (
    owner_id uuid NOT NULL REFERENCES auth.users(id) ON DELETE CASCADE,
    device_id text NOT NULL CHECK (device_id ~ '^[0-9a-f]{16}$'),
    session text NOT NULL CHECK (session ~ '^(0|[1-9][0-9]{0,9})$' AND session::numeric <= 4294967295),
    sequence text NOT NULL CHECK (sequence ~ '^(0|[1-9][0-9]{0,9})$' AND sequence::numeric <= 4294967295),
    received_utc timestamptz NOT NULL,
    sht_temp smallint NOT NULL,
    sht_rh integer NOT NULL CHECK (sht_rh BETWEEN 0 AND 65535),
    sht_status smallint NOT NULL CHECK (sht_status BETWEEN 0 AND 255),
    rfid_status smallint NOT NULL CHECK (rfid_status BETWEEN 0 AND 255),
    rfid_uid_len smallint NOT NULL CHECK (rfid_uid_len BETWEEN 0 AND 10),
    rfid_uid text NOT NULL CHECK (rfid_uid ~ '^([0-9A-F]{2}){0,10}$'),
    rfid_sak smallint NOT NULL CHECK (rfid_sak BETWEEN 0 AND 255),
    flags smallint NOT NULL CHECK (flags BETWEEN 0 AND 255),
    uptime_ms bigint NOT NULL CHECK (uptime_ms BETWEEN 0 AND 4294967295),
    CONSTRAINT samples_owner_device_session_sequence_key
        UNIQUE (owner_id, device_id, session, sequence)
);
CREATE INDEX IF NOT EXISTS samples_owner_received_utc
    ON public.samples (owner_id, received_utc);
ALTER TABLE public.samples ENABLE ROW LEVEL SECURITY;
ALTER TABLE public.samples FORCE ROW LEVEL SECURITY;
REVOKE ALL ON public.samples FROM PUBLIC, anon;
GRANT USAGE ON SCHEMA public TO authenticated;
GRANT SELECT, INSERT, UPDATE ON public.samples TO authenticated;
DROP POLICY IF EXISTS samples_select_own ON public.samples;
CREATE POLICY samples_select_own ON public.samples FOR SELECT TO authenticated
    USING ((SELECT auth.uid()) = owner_id);
DROP POLICY IF EXISTS samples_insert_own ON public.samples;
CREATE POLICY samples_insert_own ON public.samples FOR INSERT TO authenticated
    WITH CHECK ((SELECT auth.uid()) = owner_id);
DROP POLICY IF EXISTS samples_update_own ON public.samples;
CREATE POLICY samples_update_own ON public.samples FOR UPDATE TO authenticated
    USING ((SELECT auth.uid()) = owner_id)
    WITH CHECK ((SELECT auth.uid()) = owner_id);
