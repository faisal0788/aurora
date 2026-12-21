package main

import (
	"bytes"
	"crypto/tls"
	"crypto/x509"
	"net/http"
	"syscall"
	"unsafe"
)

// Wine 9 can have the correct root in ROOT but fail to build the chain
// through its platform verifier. Let Go verify against the same installed
// trust anchors there. Native Windows retains its platform policy.
func init() {
	if syscall.NewLazyDLL("ntdll.dll").NewProc("wine_get_version").Find() != nil {
		return
	}
	name, _ := syscall.UTF16PtrFromString("ROOT")
	store, err := syscall.CertOpenSystemStore(0, name)
	if err != nil {
		return
	}
	defer syscall.CertCloseStore(store, 0)
	roots := x509.NewCertPool()
	for c, _ := syscall.CertEnumCertificatesInStore(store, nil); c != nil; c, _ = syscall.CertEnumCertificatesInStore(store, c) {
		// The API frees the previous record on each call, so keep a private copy.
		der := bytes.Clone(unsafe.Slice(c.EncodedCert, int(c.Length)))
		if cert, err := x509.ParseCertificate(der); err == nil && cert.IsCA {
			roots.AddCert(cert)
		}
	}
	if len(roots.Subjects()) == 0 {
		return
	}
	transport := http.DefaultTransport.(*http.Transport).Clone()
	transport.TLSClientConfig = &tls.Config{RootCAs: roots, MinVersion: tls.VersionTLS12}
	client.Transport = transport
}
