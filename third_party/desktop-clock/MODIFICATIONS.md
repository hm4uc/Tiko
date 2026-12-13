# Local modifications

Upstream: `c9770e81278a729df0944dd644028c84fddec671`.

`world_clock.cpp`: expanded `CACHE_SIZE` from 4 to 64 to cover Tiko's maximum of
32 simultaneous widgets and previews, avoiding repeated timezone enumeration
when users display more than four different zones. Added this modification
notice in the source. Other imported files are unchanged.
