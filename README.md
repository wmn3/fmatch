fmatch - fumble matcher

fmatch match loh
lohman/town             (match)
nolohman/town           (no match)

fmatch match loh town
lohman/autism           (no match)
lohman/townman          (match)

Commands:
init - initialize in shell and creates a file ~/.local/share/fmatch/queries.db
match - matches and prints path
queries - lists all queries and their data
purge - sacrifice everything
help or --help
version or --version

Flags:
-c --current  - search and match current directory
-m integer --depth interger - max search depth (if current dir), 1 by default
-o --multiple  - match multiple and make user select
-q --query - expects query after this (you are supposed to make an alias like f instead of typing everything of course)
-a --ask  - ask for confirmation
-n --notify - notify the user about what got matched
-f --file  - match file
-d --directory - match directories
-s --symlink - match symlinks
-n --no-save - doesn't save query in db
