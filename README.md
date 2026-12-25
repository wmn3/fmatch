fmatch - fumble matcher

fmatch match loh
lohman/town             [match]
nolohman/town           [no match]

fmatch match loh town
lohman/autism           [no match]
lohman/townman          [match]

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
-v --ask  - ask for confirmation
-n --notify - notify the user about what got matched
-f --file  - match file
-d --directory - match directories
-s --symlink  - match symlinks


Usage example:
fmatch cd queryman
# cds
fmatch -n ls queryman
# lists what is in matching query
fmatch -v mv ./first second
# mvs
fmatch -v rm match
# rms
fmatch -fa | nvim


~/.config/fmatch/config:
score = score * 67 if last_visit.days_ago > 67
else 67
