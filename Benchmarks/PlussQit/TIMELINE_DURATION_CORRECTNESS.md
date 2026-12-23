# Timeline and Duration against numpy and pandas

Differential check of `pluss::Timeline` and `pluss::Duration`. The same inputs, generated once in numpy, go to a reference and to the library; dtype, shape and every value are compared. numpy supplies the tensor behaviour (its `datetime64` and `timedelta64` arrays have any rank, broadcast and propagate NaT); pandas supplies calendar fields, calendar moves, rounding and time zones on the flattened values, reshaped afterwards; time-zone offsets come from Python's `zoneinfo` over the same IANA database, because pandas drops the seconds of a historical offset. Neither library has a temporal tensor with calendars, so shape and calendar results are checked against different references.

## Environment

numpy 2.4.3, pandas 2.2.3, tzdata 2025.1, python 3.12.9, macOS-27.2.1-arm64-arm-64bit. Release build through `pluss`. Inputs: seed 0; edge instants (epoch, leap days, month and year ends, daylight-saving transitions, nanosecond fractions, NaT), random instants, shapes `()`, `(0,)`, `(1,)`, `(7,)`, `(3, 4)`, `(2, 3, 4)`.

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH
python3 PlussQit/benchmarks/diff/timeline_diff.py \
  './tool/pluss run --project . --build-dir <folder> PlussQit/benchmarks/diff/timeline_diff.cpp --' \
  --out=PlussQit/benchmarks/TIMELINE_DURATION_CORRECTNESS.md
```

## Results

10043 cases over 14 zones, from 1700 to 2250. A row passes when every case matches. Where the reference has no single answer for an element (a local time that falls in a daylight-saving gap or overlap), that element is not compared; an error from the library on such a case counts as the library's answer.

**Table 1. Accuracy: cases per method and how the library compares with the reference**

| Method | Cases | Same | Reference rejects | Library also rejects | Library returns a result | Mismatches | Status |
|---|---:|---:|---:|---:|---:|---:|---|
| `d.abs` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `d.add` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `d.ceil` | 48 | 48 | 0 | 0 | 0 | 0 | pass |
| `d.clip` | 12 | 12 | 0 | 0 | 0 | 0 | pass |
| `d.eq` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `d.floor` | 48 | 48 | 0 | 0 | 0 | 0 | pass |
| `d.floordiv` | 42 | 42 | 0 | 0 | 0 | 0 | pass |
| `d.ge` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `d.gt` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `d.isnat` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `d.le` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `d.lt` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `d.max` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `d.min` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `d.mod` | 36 | 36 | 0 | 0 | 0 | 0 | pass |
| `d.mul` | 30 | 30 | 0 | 0 | 0 | 0 | pass |
| `d.ne` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `d.neg` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `d.round` | 48 | 48 | 0 | 0 | 0 | 0 | pass |
| `d.sign` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `d.sort` | 6 | 3 | 3 | 3 | 0 | 0 | pass |
| `d.sub` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `d.total_days` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `d.total_hours` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `d.total_microseconds` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `d.total_milliseconds` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `d.total_minutes` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `d.total_nanoseconds` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `d.total_seconds` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `d.total_weeks` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `d.unique` | 6 | 3 | 3 | 3 | 0 | 0 | pass |
| `t.add_days` | 672 | 672 | 0 | 0 | 0 | 0 | pass |
| `t.add_duration` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.add_hours` | 672 | 672 | 0 | 0 | 0 | 0 | pass |
| `t.add_minutes` | 672 | 672 | 0 | 0 | 0 | 0 | pass |
| `t.add_months` | 672 | 644 | 28 | 28 | 0 | 0 | pass |
| `t.add_nanos` | 30 | 30 | 0 | 0 | 0 | 0 | pass |
| `t.add_seconds` | 672 | 672 | 0 | 0 | 0 | 0 | pass |
| `t.add_years` | 504 | 476 | 28 | 28 | 0 | 0 | pass |
| `t.ceil` | 336 | 336 | 0 | 0 | 0 | 0 | pass |
| `t.day` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.dayofyear` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.diff` | 7 | 5 | 2 | 1 | 1 | 0 | pass |
| `t.eq` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.fields_after_convert` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.floor` | 336 | 336 | 0 | 0 | 0 | 0 | pass |
| `t.ge` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.gt` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.hour` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.is_business_day` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.is_leap_year` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.is_month_end` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.is_month_start` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.is_quarter_end` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.is_quarter_start` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.is_weekend` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.is_year_end` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.is_year_start` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.isnat` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `t.le` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.lt` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.max` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `t.microsecond` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.millisecond` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.min` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `t.minute` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.month` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.nanosecond` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.ne` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.period_start` | 504 | 504 | 0 | 0 | 0 | 0 | pass |
| `t.quarter` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.round` | 336 | 336 | 0 | 0 | 0 | 0 | pass |
| `t.second` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.set_day` | 36 | 36 | 0 | 0 | 0 | 0 | pass |
| `t.set_hour` | 36 | 36 | 0 | 0 | 0 | 0 | pass |
| `t.set_minute` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.set_month` | 36 | 28 | 8 | 8 | 0 | 0 | pass |
| `t.set_second` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.set_year` | 24 | 18 | 6 | 6 | 0 | 0 | pass |
| `t.shift` | 1512 | 1512 | 0 | 0 | 0 | 0 | pass |
| `t.sort` | 6 | 3 | 3 | 3 | 0 | 0 | pass |
| `t.sub_duration` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.tz_convert` | 168 | 168 | 0 | 0 | 0 | 0 | pass |
| `t.tz_localize` | 336 | 336 | 0 | 0 | 0 | 0 | pass |
| `t.unique` | 6 | 3 | 3 | 3 | 0 | 0 | pass |
| `t.week` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.weekday` | 84 | 84 | 0 | 0 | 0 | 0 | pass |
| `t.year` | 84 | 84 | 0 | 0 | 0 | 0 | pass |

Columns: Same is the cases where every compared element matched. Reference rejects counts cases the reference refuses; of those, Library also rejects and Library returns a result add up to it.

Method names: `t.` is a `Timeline` method and `d.` a `Duration` method.

## History

The first run of this check, before the library read the IANA database, covered four zones (UTC, America/Edmonton, America/New_York, Europe/London) with the current daylight-saving rules applied to every year, and judged results only from 2007 to 2037. It left three rows open. Table 2 keeps them, with what each showed and how it ended.

**Table 2. Accuracy: rows that were open before the library read the IANA database**

| Method | Cases | Same | Mismatches | What it showed | Now |
|---|---:|---:|---:|---|---|
| `t.tz_convert` | 108 | 48 | 60 | Every zone but the four named was refused with `Unknown timezone` | pass |
| `t.hour_other_zones` | 30 | 0 | 30 | The hour in Asia/Kolkata, Australia/Lord_Howe, Pacific/Chatham, Europe/Paris and Asia/Tokyo could not be read | pass (the zones are now in the main table) |
| `t.hour_before_2007` | 12 | 0 | 0 | Dates before 2007 in America/Edmonton and Europe/London got the 2007 rules (Europe/London in 1969 should be UTC+1; Edmonton in 1900 should be local mean time) | pass (every method is now checked from 1700 to 2250) |

Table 2 keeps the earlier result. The two `Duration` rows opened by the same first run, `d.ne` and `d.mod`, were fixed earlier and show as pass in Table 1.

## Mismatches

None.
