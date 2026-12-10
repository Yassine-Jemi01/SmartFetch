Name:           smartfetch
Version:        1.1.0
Release:        1%{?dist}
Summary:        Lightweight system information tool written in C
License:        MIT
URL:            https://github.com/Yassine-Jemi01/SmartFetch
Source0:        https://github.com/Yassine-Jemi01/SmartFetch/archive/refs/tags/v%{version}.tar.gz

BuildRequires:  gcc
BuildRequires:  make
BuildRequires:  libcurl-devel
Requires:       libcurl

%description
SmartFetch is a lightweight system information utility written in C. It
displays system details and distribution ASCII art without heavy runtime
dependencies.

%prep
%autosetup -n SmartFetch-%{version}

%build
make CFLAGS="%{optflags} -std=c11 -Wall -Wextra"

%install
make PREFIX=%{_prefix} DESTDIR=%{buildroot} install

%files
%license LICENSE
%doc README.md CHANGELOG.md
%{_bindir}/sfetch
%{_datadir}/smartfetch/
%{_mandir}/man1/sfetch.1*

%changelog
* Thu Dec 10 2026 Yassine Jemi <maintainer@example.invalid> - 1.1.0-1
- Initial RPM packaging for SmartFetch 1.1.0.
