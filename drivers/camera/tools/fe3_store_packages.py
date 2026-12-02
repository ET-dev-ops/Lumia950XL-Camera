r"""Query Microsoft's Store delivery service (FE3) for a Store product's packages, optionally download some.

Default: metadata only. Lists every package of the product's WU category with its file size and SHA-1
digest (as published by FE3). With --match it also asks GetExtendedUpdateInfo2 for the CDN URLs of the
matching packages. With --download DIR (needs --match) it downloads those packages from Microsoft's CDN
(only hosts ending in .delivery.mp.microsoft.com are accepted) and checks size and SHA-1 against FE3.

This is the same protocol the Microsoft Store client uses (GetCookie, SyncUpdates, GetExtendedUpdateInfo2).
Packages stay Microsoft-signed; Windows verifies the signature again at install time.

Examples (run with python -I):
  fe3_store_packages.py                                        # Windows Camera, list only
  fe3_store_packages.py --match 2022.2505.2.0                  # plus CDN URLs (not downloaded)
  fe3_store_packages.py --match 2022.2505.2.0 --download testing\apps\windows-camera

Downloaded packages are Microsoft's: keep them local, do not redistribute.
"""
import argparse
import base64
import datetime
import hashlib
import html
import json
import pathlib
import re
import sys
import urllib.parse
import urllib.request
import uuid

CAMERA_CATEGORY = "cd5d53b1-33f7-4a95-b111-f51f187c7130"  # Windows Camera (9WZDNCRFJBBG) WuCategoryId, from displaycatalog
FE3 = "https://fe3.delivery.mp.microsoft.com/ClientWebService/client.asmx"
ALLOWED_HOST_SUFFIX = ".delivery.mp.microsoft.com"
NS = 'xmlns="http://www.microsoft.com/SoftwareDistribution/Server/ClientWebService"'
# Non-leaf update IDs the Store client reports as installed; without them SyncUpdates returns no app packages.
NONLEAF = [1, 2, 3, 11, 19, 544, 549, 2359974, 2359977, 5169044, 8788830, 23110993, 23110994, 54341900, 54343656,
           59830006, 59830007, 59830008, 60484010, 62450018, 62450019, 62450020, 66027979, 66053150, 97657898,
           98822896, 98959022, 98959023, 98959024, 98959025, 98959026, 104433538, 104900364, 105489019, 117765322,
           129905029, 130040031, 132387090, 132393049, 133399034, 138537048, 140377312, 143747671, 158941041,
           158941042, 158941043, 158941044, 159123858, 159130928, 164836897, 164847386, 164848327, 164852241,
           164852246, 164852252, 164852253]


def ts(t):
    return t.strftime("%Y-%m-%dT%H:%M:%S.%f")[:-3] + "Z"


def envelope(action, to, body):
    now = datetime.datetime.now(datetime.timezone.utc)
    security = (
        '<o:Security s:mustUnderstand="1" xmlns:o="http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-secext-1.0.xsd">'
        f'<Timestamp xmlns="http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-utility-1.0.xsd"><Created>{ts(now)}</Created>'
        f'<Expires>{ts(now + datetime.timedelta(minutes=5))}</Expires></Timestamp>'
        '<wuws:WindowsUpdateTicketsToken wsu:id="ClientMSA" xmlns:wsu="http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-utility-1.0.xsd" '
        'xmlns:wuws="http://schemas.microsoft.com/msus/2014/10/WindowsUpdateAuthorization"><TicketType Name="MSA" Version="1.0" Policy="MBI_SSL"><User/></TicketType>'
        '</wuws:WindowsUpdateTicketsToken></o:Security>')
    return ('<s:Envelope xmlns:a="http://www.w3.org/2005/08/addressing" xmlns:s="http://www.w3.org/2003/05/soap-envelope"><s:Header>'
            f'<a:Action s:mustUnderstand="1">http://www.microsoft.com/SoftwareDistribution/Server/ClientWebService/{action}</a:Action>'
            f'<a:MessageID>urn:uuid:{uuid.uuid4()}</a:MessageID><a:To s:mustUnderstand="1">{to}</a:To>{security}</s:Header>'
            f'<s:Body>{body}</s:Body></s:Envelope>')


def post(url, xml):
    req = urllib.request.Request(url, data=xml.encode("utf-8"), headers={
        "Content-Type": "application/soap+xml; charset=utf-8",
        "User-Agent": "Windows-Update-Agent/10.0.10011.16384 Client-Protocol/2.50"})
    with urllib.request.urlopen(req, timeout=120) as r:
        return r.read().decode("utf-8")


def device_attributes(os_version, arch):
    return ("E:BranchReadinessLevel=CBB&amp;FlightRing=Retail&amp;InstallLanguage=en-US&amp;OSUILocale=en-US&amp;InstallationType=Client"
            f"&amp;OSSkuId=48&amp;App=WU&amp;AppVer={os_version}&amp;OSArchitecture={arch}&amp;IsFlightingEnabled=0&amp;TelemetryLevel=1"
            f"&amp;WuClientVer={os_version}&amp;OSVersion={os_version}&amp;DeviceFamily=Windows.Desktop")


def list_packages(category, attrs):
    now = datetime.datetime.now(datetime.timezone.utc)
    cookie_xml = post(FE3, envelope("GetCookie", FE3,
        f"<GetCookie {NS}><oldCookie></oldCookie><lastChange>2015-10-21T17:01:07.1472913Z</lastChange>"
        f"<currentTime>{ts(now)}</currentTime><protocolVersion>1.40</protocolVersion></GetCookie>"))
    cookie = re.search(r"<EncryptedData>(.*?)</EncryptedData>", cookie_xml).group(1)
    body = (f"<SyncUpdates {NS}><cookie><Expiration>2045-03-11T02:02:48Z</Expiration><EncryptedData>{cookie}</EncryptedData></cookie><parameters>"
            "<ExpressQuery>false</ExpressQuery><InstalledNonLeafUpdateIDs>" + "".join(f"<int>{i}</int>" for i in NONLEAF) +
            "</InstalledNonLeafUpdateIDs><OtherCachedUpdateIDs/><SkipSoftwareSync>false</SkipSoftwareSync>"
            "<NeedTwoGroupOutOfScopeUpdates>true</NeedTwoGroupOutOfScopeUpdates>"
            f"<FilterAppCategoryIds><CategoryIdentifier><Id>{category}</Id></CategoryIdentifier></FilterAppCategoryIds>"
            "<TreatAppCategoryIdsAsInstalled>true</TreatAppCategoryIdsAsInstalled><AlsoPerformRegularSync>false</AlsoPerformRegularSync><ComputerSpec/>"
            "<ExtendedUpdateInfoParameters><XmlUpdateFragmentTypes><XmlUpdateFragmentType>Extended</XmlUpdateFragmentType></XmlUpdateFragmentTypes>"
            "<Locales><string>en-US</string><string>en</string></Locales></ExtendedUpdateInfoParameters>"
            "<ClientPreferredLanguages><string>en-US</string></ClientPreferredLanguages>"
            f"<ProductsParameters><SyncCurrentVersionOnly>false</SyncCurrentVersionOnly><DeviceAttributes>{attrs}</DeviceAttributes>"
            "<CallerAttributes>E:Interactive=1&amp;IsSeeker=1&amp;Acquisition=1&amp;SheddingAware=1&amp;Id=Acquisition%3BMicrosoft.WindowsStore_8wekyb3d8bbwe&amp;</CallerAttributes>"
            "<Products/></ProductsParameters></parameters></SyncUpdates>")
    sync = post(FE3, envelope("SyncUpdates", FE3, body))
    ident = {}
    for num, block in re.findall(r"<UpdateInfo><ID>(\d+)</ID>(.*?)</UpdateInfo>", sync, re.S):
        u = re.search(r'<UpdateIdentity UpdateID="([^"]+)" RevisionNumber="(\d+)"', html.unescape(block))
        if u:
            ident[num] = (u.group(1), int(u.group(2)))
    pkgs = []
    for num, block in re.findall(r"<Update><ID>(\d+)</ID>(.*?)</Update>", sync, re.S):
        for f in re.finditer(r"<File ([^>]*)>", html.unescape(block)):
            a = dict(re.findall(r'(\w+)="([^"]*)"', f.group(1)))
            if a.get("InstallerSpecificIdentifier") and num in ident:
                pkgs.append({"moniker": a["InstallerSpecificIdentifier"], "file": a.get("FileName"), "size": int(a.get("Size", 0)),
                             "sha1_b64": a.get("Digest"), "digest_alg": a.get("DigestAlgorithm"), "modified": a.get("Modified"),
                             "update_id": ident[num][0], "revision": ident[num][1]})
    return sorted(pkgs, key=lambda p: p["moniker"])


def file_urls(pkg, attrs):
    sec = FE3 + "/secured"
    body = (f"<GetExtendedUpdateInfo2 {NS}><updateIDs><UpdateIdentity><UpdateID>{pkg['update_id']}</UpdateID>"
            f"<RevisionNumber>{pkg['revision']}</RevisionNumber></UpdateIdentity></updateIDs><infoTypes>"
            "<XmlUpdateFragmentType>FileUrl</XmlUpdateFragmentType><XmlUpdateFragmentType>FileDecryption</XmlUpdateFragmentType></infoTypes>"
            f"<deviceAttributes>{attrs}</deviceAttributes></GetExtendedUpdateInfo2>")
    return [html.unescape(u) for u in re.findall(r"<Url>(.*?)</Url>", post(sec, envelope("GetExtendedUpdateInfo2", sec, body)))]


def download(pkg, urls, out_dir):
    guid = pathlib.PurePosixPath(pkg["file"]).stem
    cands = [u for u in urls if guid in urllib.parse.urlsplit(u).path]
    if not cands:
        sys.exit(f"no URL for {pkg['file']}: {urls}")
    url = cands[0]
    host = urllib.parse.urlsplit(url).hostname or ""
    if not host.endswith(ALLOWED_HOST_SUFFIX):
        sys.exit(f"refusing non-Microsoft host {host}")
    ext = pathlib.PurePosixPath(pkg["file"]).suffix
    dest = pathlib.Path(out_dir) / (pkg["moniker"] + ext)
    dest.parent.mkdir(parents=True, exist_ok=True)
    tmp = dest.with_suffix(dest.suffix + ".part")
    # FE3 hands out http:// CDN links. Try the same link over https first; integrity comes from the SHA-1 that
    # FE3 published over https (checked below) and from the package signature Windows checks at install.
    for attempt in ([urllib.parse.urlunsplit(("https",) + urllib.parse.urlsplit(url)[1:])] if url.startswith("http://") else []) + [url]:
        sha1, sha256, n = hashlib.sha1(), hashlib.sha256(), 0
        try:
            with urllib.request.urlopen(urllib.request.Request(attempt, headers={"User-Agent": "Microsoft-Delivery-Optimization/10.0"}), timeout=120) as r, open(tmp, "wb") as f:
                while chunk := r.read(1 << 20):
                    f.write(chunk); sha1.update(chunk); sha256.update(chunk); n += len(chunk)
            print(f"fetched over {urllib.parse.urlsplit(attempt).scheme}")
            break
        except OSError as e:  # URLError, SSL errors and timeouts are all OSError subclasses
            print(f"{urllib.parse.urlsplit(attempt).scheme} failed: {e}")
    else:
        sys.exit("download failed")
    got = base64.b64encode(sha1.digest()).decode()
    if n != pkg["size"] or got != pkg["sha1_b64"]:
        tmp.unlink()
        sys.exit(f"{dest.name}: size {n} / sha1 {got} do not match FE3 ({pkg['size']} / {pkg['sha1_b64']}); deleted")
    tmp.replace(dest)
    meta = dict(pkg, host=host, sha256=sha256.hexdigest().upper(), downloaded=ts(datetime.datetime.now(datetime.timezone.utc)), path=str(dest))
    dest.with_suffix(dest.suffix + ".json").write_text(json.dumps(meta, indent=1), encoding="utf-8")
    print(f"downloaded {dest} {n:,} bytes from {host}; SHA-1 matches FE3; SHA-256 {meta['sha256']}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--category", default=CAMERA_CATEGORY)
    ap.add_argument("--os-version", default="10.0.22000.1")
    ap.add_argument("--arch", default="ARM64")
    ap.add_argument("--match", nargs="*", default=[], help="package versions/monikers to resolve (exact version, e.g. 2022.2505.2.0)")
    ap.add_argument("--download", metavar="DIR", help="download the matched packages into DIR (needs --match)")
    ap.add_argument("--json", metavar="FILE", help="write the package list as JSON")
    a = ap.parse_args()
    if a.download and not a.match:
        ap.error("--download needs --match")
    attrs = device_attributes(a.os_version, a.arch)
    pkgs = list_packages(a.category, attrs)
    for p in pkgs:
        print(f"{p['moniker']:<72} {p['size']:>11,}  sha1={p['sha1_b64']}")
    hits = [p for p in pkgs if any(p["moniker"].split("_")[1] == m or p["moniker"] == m for m in a.match)]
    for m in a.match:
        if not any(p["moniker"].split("_")[1] == m or p["moniker"] == m for p in pkgs):
            sys.exit(f"no package matches {m}")
    for p in hits:
        p["urls"] = file_urls(p, attrs)
        print("URL", p["moniker"], [re.sub(r"\?.*", "?...", u) for u in p["urls"]])
        if a.download:
            download(p, p["urls"], a.download)
    if a.json:
        pathlib.Path(a.json).write_text(json.dumps(pkgs, indent=1), encoding="utf-8")
    print(f"{len(pkgs)} packages")


if __name__ == "__main__":
    main()
