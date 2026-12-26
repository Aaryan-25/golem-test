# Personal settings. Change these and run `shilp-rebuild`.
{
  user = "shilpkaar";       # your account name (never shown or typed at login)
  githubRepo = "Aaryan-25/shilp";   # where shilp-update gets and sends the recipe
  timeZone = "Asia/Kolkata";
  keyboardLayout = "us";

  # Hard limits per zone (RAM, CPU). 100% CPU = one full core; this laptop has 2.
  limits = {
    red     = { memory = "1G";   cpu = "50%";  };
    offline = { memory = "1500M"; cpu = "100%"; };
    yellow  = { memory = "2G";   cpu = "150%"; };
    green   = { memory = "2500M"; cpu = "180%"; };
  };

  # The red alert: dismissed by pressing this key this many times.
  alert = { key = "space"; presses = 3; };

  # Starting colours for the few things set before your session starts. The live look
  # (colours, veil, wallpaper, fonts, focus line) is in look.conf: Control Panel, LOOK.
  # Shadow is the default face; Negative (Super+I) is ink on pale paper.
  theme = {
    void  = "#050506";   # background everywhere
    shade = "#14161c";   # selected item, quiet surfaces
    mist  = "#6f7484";   # dim text, inactive things
    text  = "#c8ccd8";   # normal text
    pale  = "#e6e9f2";   # bright text, focus line
  };
  themeNegative = {
    void  = "#eceae4";   # pale paper
    shade = "#d6d3ca";
    mist  = "#7a776f";
    text  = "#26252a";
    pale  = "#0b0b0d";   # ink: strongest text, focus line
  };
}
