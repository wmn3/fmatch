fmatch - fumble matcher

fmatch match -d loh
lohman/town             (match)
nolohman/town           (no match)

fmatch match -d loh town
lohman/autism           (no match)
lohman/townman          (match)

Commands:
init (shell name) - initialize in shell
default (shell name optional) - create default configuration
match (query) - matches and prints path
queries - lists all queries and their data
purge - sacrifice everything
back - go to previous directory (not implemented)
help or --help
version or --version

Flags:
-c --current  - search and match current directory
-q --query - expects query after this
-f --file  - match file
-d --directory - match directories
-s --symlink - match symlinks
-n --no-save - doesn't save query in db
-i --intersect - allow intersection in matching (not implemented)
