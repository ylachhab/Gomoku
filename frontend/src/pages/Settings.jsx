import { useState } from "react";
import { Check } from "lucide-react";

const avatars = [
  { name: "Ronin", src: "/avatars/settings/ronin.png" },
  { name: "Samurai", src: "/avatars/settings/samurai.png" },
  { name: "Sakura", src: "/avatars/settings/sakura.png" },
];

const backgrounds = [
  { name: "Autumn forest", src: "/backgrounds/settings/autumn.png" },
  { name: "Bamboo grove", src: "/backgrounds/settings/bamboo.png" },
  { name: "Fuji lake", src: "/backgrounds/settings/fuji-lake.png" },
  { name: "Japanese garden", src: "/backgrounds/settings/japanese-garden.png" },
  { name: "Night pagoda", src: "/backgrounds/settings/night-pagoda.png" },
  { name: "Tea room", src: "/backgrounds/settings/tea-room.png" },
];

const focusStyle =
  "focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-[#245437] focus-visible:ring-offset-4 focus-visible:ring-offset-[#F7E5CB]";

function SelectionBadge() {
  return (
    <span
      className="pointer-events-none absolute flex h-6 w-6 -bottom-2 -right-2 items-center justify-center rounded-full bg-[#245437] text-white"
      aria-hidden="true"
    >
      <Check className="h-3 w-3" strokeWidth={3} />
    </span>
  );
}
function SelectionBadgeAvatar() {
  return (
    <span
      className="pointer-events-none absolute flex h-6 w-6 -bottom-0.5 -right-0.5 items-center justify-center rounded-full bg-[#245437] text-white"
      aria-hidden="true"
    >
      <Check className="h-3 w-3" strokeWidth={3} />
    </span>
  );
}

export default function Setting() {
  const [saved, setSaved] = useState({
    avatar: avatars[0].src,
    background: backgrounds[0].src,
  });
  const [selection, setSelection] = useState(saved);
  const [message, setMessage] = useState("");
  const changed =
    selection.avatar !== saved.avatar ||
    selection.background !== saved.background;

  function choose(field, value) {
    setSelection((current) => ({ ...current, [field]: value }));
    setMessage("");
  }

  function saveSettings() {
    setSaved({ ...selection });
    setMessage("Changes applied.");
  }

  return (
    <main className="relative isolate min-h-[calc(100vh-73px)] bg-[#F5E6D0] px-2 py-4 text-[#232C22] sm:px-6 sm:py-4 lg:py-4">
      <div
        className="pointer-events-none absolute inset-0 -z-10"
        aria-hidden="true"
      >
        <img
          src="/backgrounds/appBackg.png"
          alt=""
          className="h-full w-full object-cover opacity-80"
        />
      </div>
      <section
        aria-labelledby="settings-title"
        className="mx-auto w-full max-w-5xl rounded-3xl border border-[#B58C5E] bg-[#F7E5CB]/95 p-1 shadow-xl sm:p-4 lg:p-4"
      >
        <header className="mb-3 ml-6">
          <h1
            id="settings-title"
            className="font-inria text-3xl font-bold text-[#2E0F06] "
          >
            Settings
          </h1>
          <p className="mt-1 font-inria text-sm text-[#88765F]">
            Make your space your own.
          </p>
        </header>

        <div className="rounded-2xl border border-[#DCC5A4] p-3">
          <div className="flex flex-col gap-2 md:flex-row ">
            <section aria-labelledby="avatar-title" className="w-full md:w-1/2">
              <h2
                id="avatar-title"
                className="font-inria text-xl font-bold text-[#2E0F06]"
              >
                Profile picture
              </h2>
              <div className="mt-6 flex flex-col items-center gap-6 md:mt-10">
                <img
                  src={selection.avatar}
                  alt="Selected profile picture"
                  className="h-44 w-44 rounded-full border-[3px] border-[#245437] object-cover p-[2px] lg:h-52 lg:w-52"
                />
                <div className="grid w-full max-w-[320px] grid-cols-3 gap-2 sm:gap-3">
                  {avatars.map((avatar) => (
                    <button
                      key={avatar.src}
                      type="button"
                      onClick={() => choose("avatar", avatar.src)}
                      aria-label={`Choose ${avatar.name}`}
                      aria-pressed={selection.avatar === avatar.src}
                      className={`relative aspect-square min-w-0 rounded-full border-[3px] bg-[#F7E5CB] p-[1px] transition-colors ${focusStyle} ${selection.avatar === avatar.src ? "border-[#245437]" : "border-transparent hover:border-[#B58C5E]"}`}
                    >
                      <img
                        src={avatar.src}
                        alt=""
                        className="h-full w-full rounded-full object-cover"
                      />
                      {selection.avatar === avatar.src && (
                        <SelectionBadgeAvatar />
                      )}
                    </button>
                  ))}
                </div>
              </div>
            </section>

            <section
              aria-labelledby="background-title"
              className=" border-t border-[#DCC5A4] pt-7 md:border-l md:border-t-0 md:pl-8 md:pt-0 w-full md:w-1/2"
            >
              <h2
                id="background-title"
                className="font-inria text-xl font-bold text-[#2E0F06]"
              >
                Background
              </h2>
              <p className="mt-1 font-inria text-sm text-[#88765F]">
                Choose a scene for your board.
              </p>
              <img
                src={selection.background}
                alt="Selected board background"
                className="mt-5 aspect-[5/2] w-full rounded-xl object-cover"
              />
              <div className="mt-3 grid grid-cols-3 gap-2 sm:gap-3">
                {backgrounds.map((background) => (
                  <button
                    key={background.src}
                    type="button"
                    onClick={() => choose("background", background.src)}
                    aria-label={`Choose ${background.name}`}
                    aria-pressed={selection.background === background.src}
                    className={`relative aspect-[3/2] min-w-0 rounded-xl border-[3px] p-[2px] transition-colors ${focusStyle} ${selection.background === background.src ? "border-[#245437]" : "border-transparent hover:border-[#B58C5E]"}`}
                  >
                    <img
                      src={background.src}
                      alt=""
                      className="h-full w-full rounded-lg object-cover"
                    />
                    {selection.background === background.src && (
                      <SelectionBadge />
                    )}
                  </button>
                ))}
              </div>
            </section>
          </div>

          <footer className="mt-7 flex flex-col gap-4 border-t border-[#DCC5A4] pt-5 sm:flex-row sm:items-center sm:justify-between">
            <p role="status" className="min-h-5 text-sm text-[#52644C]">
              {message}
            </p>
            <div className="flex justify-end gap-3">
              <button
                type="button"
                disabled={!changed}
                onClick={() => {
                  setSelection({ ...saved });
                  setMessage("");
                }}
                className={`rounded-lg border border-[#9C7853] px-6 py-2.5 font-inria text-[#5E3827] transition-colors hover:bg-[#EBD7B9] disabled:cursor-default disabled:opacity-50 ${focusStyle}`}
              >
                Cancel
              </button>
              <button
                type="button"
                disabled={!changed}
                onClick={saveSettings}
                className={`rounded-lg bg-[#23321F] px-6 py-2.5 font-inria font-bold text-[#FFF8EB] transition-colors hover:bg-[#34502D] disabled:cursor-default disabled:opacity-50 ${focusStyle}`}
              >
                Save changes
              </button>
            </div>
          </footer>
        </div>
      </section>
    </main>
  );
}
