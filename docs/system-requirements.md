# RepuTrust — System Requirements

Version 0.2 · 06.11.2026 · Author: Ermalovich M.S.

Source: approved business requirements ([srs/RepuTrust-vision-scope.md](../srs/RepuTrust-vision-scope.md), pull-request #42). Trace uses its identifiers: BG (business goals), F (functions), R (risks), section numbers.

Priority scale: 10 (highest) … 50 (lowest). Estimates are in ideal developer hours.

## 1. Functional requirements

| ID | Title | Priority | Estimate, h | Trace |
|---|---|---|---|---|
| SYS-001 | Project skeleton and database schema (transactional integrity) | 10 | 20 | R-5 |
| SYS-002 | Platform adapter: users, roles, completed deals | 10 | 20 | 2.3, R-1 |
| SYS-003 | Submit a review (score 1–5, text ≤ 2000 chars) for a completed deal, one review per deal and author | 10 | 24 | F-1, R-1 |
| SYS-004 | Calculate and recalculate rating (time-weighted average); a user with no reviews has no rating | 10 | 20 | F-2, BG-4 |
| SYS-005 | Rating API `GET /api/v1/users/{id}/rating` | 10 | 16 | F-3, BG-3 |
| SYS-007 | Review history with versions | 20 | 14 | F-1, BG-4 |
| SYS-008 | User profile page | 20 | 24 | F-6 |
| SYS-009 | "Open dispute" form: reason (false information, insult, review not from a deal, platform rules violation, other), description, evidence files | 20 | 28 | F-4, BG-2 |
| SYS-010 | Dispute resolution by moderator (keep review / hide review / decision with mandatory justification) | 30 | 28 | F-5, BG-2, BG-4 |
| SYS-014 | E-mail notifications about new reviews and dispute status | 20 | 24 | 3.2 (moved to release 1 in round 2) |
| SYS-010b | Dispute: "request additional materials" flow | 40 | 12 | F-5 (extension) |
| SYS-011 | Dispute deadline highlighting (5 working days) | 50 | 8 | F-5, BG-2 |
| SYS-015 | Public reply of a user to a review | 30 | 12 | 3.2 (moved to release 2) |

## 2. Non-functional requirements

| ID | Title | Priority | Estimate, h | Trace |
|---|---|---|---|---|
| SYS-006 | API key authentication and role checks | 20 | 16 | 1.4, 2.3 |
| SYS-013 | Automated tests (rating formula, API, disputes) | 20 | 24 | R-4 |
| SYS-016 | Performance: API p95 ≤ 300 ms at 100 rps, up to 100 000 reviews | 20 | included in SYS-005 | BG-3, R-3 |
| SYS-017 | Personal data protection: store only required data | 20 | included in SYS-001 | R-5 |
| SYS-012 | Logging and metrics | 50 | 12 | BG-2, BG-3 |
| SYS-018 | Availability 99.5 % per month (operational target) | 40 | 0 | R-3 |

## 3. Clarification from review (pull-request #42)

A user with no reviews has no rating: the API returns `rating = null` and `reviewsCount = 0`, the profile shows "No reviews yet". No initial rating is assigned. (SYS-004, SYS-005, SYS-008.)

## 4. Priority history

| ID | Initial | After round 1 | After round 2 |
|---|---|---|---|
| SYS-011 | 40 | 50 | 50 |
| SYS-012 | 40 | 50 | 50 |
| SYS-010b | included in SYS-010 | 40 (split off) | 40 |
| SYS-014 | 40 (release 2) | 40 | 20 (moved to release 1) |
| SYS-015 | 40 (release 2) | 40 | 30 (stays in release 2) |
