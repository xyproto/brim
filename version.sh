#!/bin/sh -e
#
# Self-modifying script that updates the version numbers
#

# The current version goes here, as the default value
VERSION=${1:-'1.0.0'}

if [ -z "$1" ]; then
  echo "The current version is $VERSION, pass the new version as the first argument if you wish to change it"
  exit 0
fi

echo "Setting the version to $VERSION"

cd "$(dirname "$0")"
d=$(LC_ALL=C date +'%d %b %Y')
echo "$VERSION" > VERSION
sed -i "s/^\.TH BRIM 1 .*/.TH BRIM 1 \"$d\" \"$VERSION\" \"Brim\"/" brim.1
sed -E -i "s/^\* Version: [[:digit:]]+\.[[:digit:]]+\.[[:digit:]]+/* Version: $VERSION/" README.md
sed -E -i "s/^VERSION=\\$\{1:-'[[:digit:]]+\.[[:digit:]]+\.[[:digit:]]+'\}/VERSION=\${1:-'$VERSION'}/" version.sh
