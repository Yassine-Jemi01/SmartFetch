# Debian package metadata

The Debian packaging metadata lives here to keep distribution-specific files
under `packaging/`. From a clean SmartFetch source checkout, copy it into the
source root and build:

```sh
cp -a packaging/debian ./debian
dpkg-buildpackage -us -uc -b
```

Build dependencies: `debhelper-compat (= 13)`, GCC, make and
`libcurl4-openssl-dev`.
