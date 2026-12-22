# Timeline and Duration against numpy and pandas

Differential check of `pluss::Timeline` and `pluss::Duration`. The same inputs, generated once in numpy, go to a reference and to the library; dtype, shape and every value are compared. numpy supplies the tensor behaviour (its `datetime64` and `timedelta64` arrays have any rank, broadcast and propagate NaT); pandas supplies calendar fields, calendar moves, rounding and time zones on the flattened values, reshaped afterwards. Neither library has a temporal tensor with calendars, so shape and calendar results are checked against different references.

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

3389 cases. A row passes when every case matches. Where the reference has no single answer for an element (a local time that falls in a daylight-saving gap or overlap, or a result outside the years 2007 to 2037 for a zone other than UTC, because the library's rules are the current ones), that element is not compared; an error from the library on such a case counts as the library's answer.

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
| `t.add_days` | 192 | 192 | 0 | 0 | 0 | 0 | pass |
| `t.add_duration` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.add_hours` | 192 | 192 | 0 | 0 | 0 | 0 | pass |
| `t.add_minutes` | 192 | 192 | 0 | 0 | 0 | 0 | pass |
| `t.add_months` | 192 | 190 | 2 | 2 | 0 | 0 | pass |
| `t.add_nanos` | 30 | 30 | 0 | 0 | 0 | 0 | pass |
| `t.add_seconds` | 192 | 192 | 0 | 0 | 0 | 0 | pass |
| `t.add_years` | 144 | 142 | 2 | 2 | 0 | 0 | pass |
| `t.ceil` | 96 | 96 | 0 | 0 | 0 | 0 | pass |
| `t.day` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.dayofyear` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.diff` | 7 | 5 | 2 | 1 | 1 | 0 | pass |
| `t.eq` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.fields_after_convert` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.floor` | 96 | 96 | 0 | 0 | 0 | 0 | pass |
| `t.ge` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.gt` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.hour` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.hour_before_2007` | 12 | 0 | 0 | 0 | 0 | 12 | open |
| `t.hour_other_zones` | 30 | 0 | 0 | 0 | 0 | 30 | open |
| `t.is_business_day` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.is_leap_year` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.is_month_end` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.is_month_start` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.is_quarter_end` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.is_quarter_start` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.is_weekend` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.is_year_end` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.is_year_start` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.isnat` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `t.le` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.lt` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.max` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `t.microsecond` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.millisecond` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.min` | 6 | 6 | 0 | 0 | 0 | 0 | pass |
| `t.minute` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.month` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.nanosecond` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.ne` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.period_start` | 144 | 144 | 0 | 0 | 0 | 0 | pass |
| `t.quarter` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.round` | 96 | 96 | 0 | 0 | 0 | 0 | pass |
| `t.second` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.set_day` | 36 | 36 | 0 | 0 | 0 | 0 | pass |
| `t.set_hour` | 36 | 36 | 0 | 0 | 0 | 0 | pass |
| `t.set_minute` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.set_month` | 36 | 30 | 6 | 6 | 0 | 0 | pass |
| `t.set_second` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.set_year` | 24 | 16 | 8 | 8 | 0 | 0 | pass |
| `t.shift` | 432 | 432 | 0 | 0 | 0 | 0 | pass |
| `t.sort` | 6 | 3 | 3 | 3 | 0 | 0 | pass |
| `t.sub_duration` | 7 | 7 | 0 | 0 | 0 | 0 | pass |
| `t.tz_convert` | 108 | 48 | 0 | 0 | 0 | 60 | open |
| `t.unique` | 6 | 3 | 3 | 3 | 0 | 0 | pass |
| `t.week` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.weekday` | 24 | 24 | 0 | 0 | 0 | 0 | pass |
| `t.year` | 24 | 24 | 0 | 0 | 0 | 0 | pass |

Columns: Same is the cases where every compared element matched. Reference rejects counts cases the reference refuses; of those, Library also rejects and Library returns a result add up to it.

Method names: `t.` is a `Timeline` method and `d.` a `Duration` method; `t.hour_other_zones` reads the hour in zones the library does not know, and `t.hour_before_2007` reads it for dates before the current daylight-saving rules began.

## Mismatches

- `t.hour_before_2007`: 12 mismatching cases
  - tz America/Edmonton, params {}, shape (): library error: unknown op t.hour_before_2007. 
  - tz America/Edmonton, params {}, shape (0,): library error: unknown op t.hour_before_2007. 
  - tz America/Edmonton, params {}, shape (1,): library error: unknown op t.hour_before_2007. 
- `t.hour_other_zones`: 30 mismatching cases
  - tz Asia/Kolkata, params {}, shape (): library error: unknown op t.hour_other_zones. 
  - tz Asia/Kolkata, params {}, shape (0,): library error: unknown op t.hour_other_zones. 
  - tz Asia/Kolkata, params {}, shape (1,): library error: unknown op t.hour_other_zones. 
- `t.tz_convert`: 60 mismatching cases
  - tz UTC, params {'to': 'Asia/Kolkata'}, shape (): library error: Unknown timezone: Asia/Kolkata (currently supported: UTC, America/Edmonton, America/New_York, Europe/London). 
  - tz UTC, params {'to': 'Asia/Kolkata'}, shape (0,): library error: Unknown timezone: Asia/Kolkata (currently supported: UTC, America/Edmonton, America/New_York, Europe/London). 
  - tz UTC, params {'to': 'Asia/Kolkata'}, shape (1,): library error: Unknown timezone: Asia/Kolkata (currently supported: UTC, America/Edmonton, America/New_York, Europe/London). 
