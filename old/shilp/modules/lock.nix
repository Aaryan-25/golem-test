# Login = lock screen. One idle screen: the veil, no username, no visible box.
# You just type your password. Wrong tries go to the truth log.
#
# - At power-on you are logged in automatically ONCE, and the session starts by
#   locking itself: nothing else runs until the password is right.
# - Super+L locks. Closing the lid sleeps; on waking it is locked unless Caps Lock was ON.
# - shilp-auth: a tiny password checker outside the sandbox, so GREEN panels can ask
#   for your password when you apply changes. It only answers OK or NO.
{ pkgs, lib, config, ... }:
let
  s = import ../settings.nix;
  tools = pkgs.callPackage ../alert/package.nix { };   # includes shilp-caps

  lock = pkgs.writeShellApplication {
    name = "shilp-lock";
    runtimeInputs = with pkgs; [ xsecurelock util-linux ];
    text = ''
      PATH=/run/current-system/sw/bin:$PATH
      read -r v _ <<< "$(shilp-look colors)"
      export XSECURELOCK_SAVER=/run/current-system/sw/bin/shilp-veil-saver
      [ "$(shilp-look get lock)" = plain ] && unset XSECURELOCK_SAVER   # LOOK: plain dark lock
      export XSECURELOCK_PASSWORD_PROMPT=hidden
      export XSECURELOCK_SHOW_USERNAME=0 XSECURELOCK_SHOW_HOSTNAME=0
      export XSECURELOCK_SHOW_DATETIME=0 XSECURELOCK_SHOW_KEYBOARD_LAYOUT=0
      export XSECURELOCK_BACKGROUND_COLOR="$v"
      export XSECURELOCK_AUTH_BACKGROUND_COLOR="$v"
      export XSECURELOCK_AUTH_FOREGROUND_COLOR="$v"   # nothing visible while typing
      export XSECURELOCK_AUTH_WARNING_COLOR="$v"
      export XSECURELOCK_AUTH_SOUNDS=0
      export XSECURELOCK_BLANK_TIMEOUT=-1
      export XSECURELOCK_DISCARD_FIRST_KEYPRESS=0
      export XSECURELOCK_SAVER_RESET_ON_AUTH_CLOSE=0
      logger -t zone "LOCK locked (''${1:-key})"
      if xsecurelock; then
        logger -t zone "LOCK unlocked"; exit 0
      fi
      # If the living scene caused the failure, lock again with a plain dark screen.
      logger -t zone "LOCK retrying without the veil"
      unset XSECURELOCK_SAVER
      if xsecurelock; then
        logger -t zone "LOCK unlocked"
      else
        logger -t zone "LOCK could not start"; exit 1
      fi
    '';
  };

  sleepLock = pkgs.writeShellApplication {
    name = "shilp-sleep-lock";
    runtimeInputs = [ tools pkgs.util-linux ];
    text = ''
      if [ "$(shilp-caps)" = on ]; then
        logger -t zone "LOCK lid closed with Caps Lock ON: not locked"; exit 0
      fi
      exec ${lock}/bin/shilp-lock lid
    '';
  };

  authCheck = pkgs.writeShellScript "shilp-auth-check" ''
    read -r -t 10 pw || exit 0
    if printf '%s\0' "$pw" | ${config.security.pam.package}/bin/unix_chkpwd ${s.user} nonull >/dev/null 2>&1; then
      echo OK
    else
      sleep 2
      ${pkgs.util-linux}/bin/logger -t zone "PASSWORD wrong (Control Panel)"
      echo NO
    fi
  '';
in {
  # Automatic login once per boot on the first screen; the session locks itself first.
  services.getty.autologinUser = s.user;
  services.getty.autologinOnce = true;
  services.getty.greetingLine = "";
  services.getty.helpLine = lib.mkForce "";

  services.logind.settings.Login = {
    HandleLidSwitch = "suspend";
    HandleLidSwitchExternalPower = "suspend";
  };

  systemd.sockets.shilp-auth = {
    description = "Shilp password checker";
    wantedBy = [ "sockets.target" ];
    listenStreams = [ "/run/shilp-auth.sock" ];
    socketConfig = {
      Accept = true;
      SocketUser = s.user;
      SocketMode = "0600";
      MaxConnections = 2;
    };
  };
  systemd.services."shilp-auth@" = {
    description = "Shilp password check";
    serviceConfig = {
      ExecStart = authCheck;
      StandardInput = "socket";
      StandardOutput = "socket";
      StandardError = "journal";
      PrivateNetwork = true;
      PrivateTmp = true;
    };
  };

  environment.systemPackages = [ lock sleepLock pkgs.xss-lock ];
}
