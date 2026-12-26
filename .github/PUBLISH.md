# Publishing the experimental version

1. Push only `main` and `v0.1.0` to Xolmir/XCMPLib. Keep local backup branches private.
2. Check Linux, Windows, macOS, Bindings and Graphics runs. Graphics downloads 15 pinned Google samples.
3. Run `.github/prepare-github.sh` with authenticated GitHub CLI access. It checks both remote commits, updates the description, adds topics and prepares a draft prerelease. Review the draft before publishing.
4. Upload [the banner](../docs/social-preview.png) in Settings → General → Social preview.
5. For the optional demo, select GitHub Actions in Settings → Pages, then run Bindings on main with `publish_demo` checked. Ordinary builds only attach the demo artifact. Verify the deployed page before adding its URL to the repository.
