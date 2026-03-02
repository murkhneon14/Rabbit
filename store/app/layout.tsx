import type { Metadata } from "next";
import "./globals.css";

export const metadata: Metadata = {
  title: "Rabbit — Your Tiny Desk Companion",
  description:
    "A cute desk companion with an OLED face, Mochi animations, Pomodoro timer, task management & BLE dashboard. Sits on your desk, keeps you productive. Pre-order from ₹999.",
  keywords:
    "desk companion, productivity, pomodoro timer, ESP32, OLED, desk robot, desk pet, task manager, rabbit",
  openGraph: {
    title: "Rabbit — Your Tiny Desk Companion",
    description:
      "A cute desk companion that keeps you focused. Mochi animations, Pomodoro timer, BLE dashboard. Pre-order from ₹999.",
    type: "website",
  },
};

export default function RootLayout({
  children,
}: Readonly<{
  children: React.ReactNode;
}>) {
  return (
    <html lang="en">
      <head>
        <link rel="preconnect" href="https://fonts.googleapis.com" />
        <link
          rel="preconnect"
          href="https://fonts.gstatic.com"
          crossOrigin="anonymous"
        />
        <link
          href="https://fonts.googleapis.com/css2?family=Inter:wght@300;400;500;600;700;800;900&family=JetBrains+Mono:wght@400;500&display=swap"
          rel="stylesheet"
        />
      </head>
      <body>{children}</body>
    </html>
  );
}
