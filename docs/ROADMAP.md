# Development roadmap

## Preview 0.1
- Native 960x544 UI, touch and controller navigation.
- Fictional offline feed, community filters, sorting, local session votes and bookmarks.
- Host model tests, cross-compilation and VPK artifact validation.

## Next
- Persistent local preferences and bounded cache; localization and accessibility.
- Original LiveArea assets; real device profiling and error logs.
- Approved Reddit API integration with distinct app identity, OAuth state verification,
  HTTPS certificate verification, cancellation, rate-limit handling and protected token storage.
- Actual comments, searches, notifications, media and account operations only after API authorization.
- Updater with signed manifests and integrity checks; no automatic install without consent.

No shared third-party OAuth credentials, impersonation, or attempts to evade API restrictions.
