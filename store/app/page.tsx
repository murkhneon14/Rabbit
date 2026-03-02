"use client";

import { useState, useEffect, useRef, useCallback } from "react";
import Image from "next/image";
import OrderFormModal from "@/components/OrderFormModal";

export default function Home() {
  const [isModalOpen, setIsModalOpen] = useState(false);
  const [showSuccess, setShowSuccess] = useState(false);
  const [paymentId, setPaymentId] = useState("");
  const [toastMessage, setToastMessage] = useState("");
  const [toastType, setToastType] = useState<"success" | "error" | "info">(
    "info"
  );
  const [toastVisible, setToastVisible] = useState(false);

  const navbarRef = useRef<HTMLElement>(null);

  // Navbar scroll effect
  useEffect(() => {
    const handleScroll = () => {
      if (navbarRef.current) {
        if (window.scrollY > 50) {
          navbarRef.current.classList.add("scrolled");
        } else {
          navbarRef.current.classList.remove("scrolled");
        }
      }
    };
    window.addEventListener("scroll", handleScroll);
    return () => window.removeEventListener("scroll", handleScroll);
  }, []);

  // Scroll animations
  useEffect(() => {
    const observer = new IntersectionObserver(
      (entries) => {
        entries.forEach((entry) => {
          if (entry.isIntersecting) {
            const siblings = entry.target.parentElement?.children;
            if (siblings) {
              const idx = Array.from(siblings).indexOf(entry.target);
              (entry.target as HTMLElement).style.transitionDelay = `${idx * 0.1
                }s`;
            }
            entry.target.classList.add("visible");
            observer.unobserve(entry.target);
          }
        });
      },
      { threshold: 0.1, rootMargin: "0px 0px -40px 0px" }
    );

    const elements = document.querySelectorAll(
      ".feature-card, .step-card, .spec-item, .roadmap-item, .stage"
    );
    elements.forEach((el) => observer.observe(el));

    return () => observer.disconnect();
  }, []);

  // Toast
  const showToast = useCallback(
    (message: string, type: "success" | "error" | "info" = "info") => {
      setToastMessage(message);
      setToastType(type);
      setToastVisible(true);
      setTimeout(() => setToastVisible(false), 4000);
    },
    []
  );

  // FAQ toggle
  const toggleFaq = (e: React.MouseEvent<HTMLDivElement>) => {
    const item = e.currentTarget;
    document.querySelectorAll(".faq-item.open").forEach((el) => {
      if (el !== item) el.classList.remove("open");
    });
    item.classList.toggle("open");
  };

  // Smooth scroll
  const scrollTo = (id: string) => {
    const el = document.getElementById(id);
    if (el) el.scrollIntoView({ behavior: "smooth", block: "start" });
  };

  // Payment handlers
  const handlePreorder = () => {
    setIsModalOpen(true);
  };

  const handlePaymentSuccess = (pid: string) => {
    setPaymentId(pid);
    setShowSuccess(true);
    setIsModalOpen(false);
    showToast("🎉 Payment successful! Welcome to the Rabbit family!", "success");
  };

  const handlePaymentError = (message: string) => {
    showToast(message, "error");
  };

  const CheckIcon = () => (
    <svg width="20" height="20" viewBox="0 0 20 20" fill="none">
      <circle cx="10" cy="10" r="10" fill="#22c55e" opacity="0.15" />
      <path
        d="M6 10l3 3 5-5"
        stroke="#22c55e"
        strokeWidth="2"
        strokeLinecap="round"
        strokeLinejoin="round"
      />
    </svg>
  );

  return (
    <>
      {/* ========== NAVBAR ========== */}
      <nav className="navbar" id="navbar" ref={navbarRef}>
        <div className="nav-inner">
          <a href="#" className="nav-logo" onClick={(e) => { e.preventDefault(); window.scrollTo({ top: 0, behavior: "smooth" }); }}>
            <span className="logo-icon">🐰</span>
            <span className="logo-text">Rabbit</span>
          </a>
          <div className="nav-links">
            <a href="#features" onClick={(e) => { e.preventDefault(); scrollTo("features"); }}>Features</a>
            <a href="#pricing" onClick={(e) => { e.preventDefault(); scrollTo("pricing"); }}>Pricing</a>
            <a href="#faq" onClick={(e) => { e.preventDefault(); scrollTo("faq"); }}>FAQ</a>
            <a href="#roadmap" onClick={(e) => { e.preventDefault(); scrollTo("roadmap"); }}>Roadmap</a>
          </div>
          <a href="#pricing" className="nav-cta" onClick={(e) => { e.preventDefault(); scrollTo("pricing"); }}>Pre-order</a>
        </div>
      </nav>

      {/* ========== HERO ========== */}
      <section className="hero" id="hero">
        <div className="hero-glow" />
        <div className="hero-content">
          <div className="hero-badge">
            <span className="badge-dot" />
            Now accepting pre-orders — Batch 1
          </div>
          <h1 className="hero-title">
            Your tiny desk buddy<br />
            <span className="gradient-text">for getting stuff done.</span>
          </h1>
          <p className="hero-subtitle">
            A cute desk companion with expressive eyes, Mochi animations &amp; a
            BLE-connected productivity dashboard. It celebrates when you finish
            tasks, focuses when you work, and sleeps when you&apos;re away.
          </p>
          <div className="hero-actions">
            <button className="btn btn-primary btn-lg" onClick={handlePreorder} id="hero-preorder-btn">
              Pre-order for ₹999
              <svg width="16" height="16" viewBox="0 0 16 16" fill="none">
                <path
                  d="M3 8h10M9 4l4 4-4 4"
                  stroke="currentColor"
                  strokeWidth="2"
                  strokeLinecap="round"
                  strokeLinejoin="round"
                />
              </svg>
            </button>
            <button className="btn btn-ghost btn-lg" onClick={() => scrollTo("features")}>
              See what it does
            </button>
          </div>
          <div className="hero-proof">
            <div className="proof-avatars">
              <div className="avatar" style={{ background: "#4ade80" }}>N</div>
              <div className="avatar" style={{ background: "#60a5fa" }}>R</div>
              <div className="avatar" style={{ background: "#f472b6" }}>S</div>
              <div className="avatar" style={{ background: "#facc15" }}>A</div>
            </div>
            <span className="proof-text">Join 20+ early supporters</span>
          </div>
        </div>

        {/* Hero Product Image */}
        <div className="hero-images">
          <div className="hero-image-card hero-image-secondary">
            <Image
              src="/rabbit-hero-1.jpeg"
              alt="Rabbit desk companion close-up showing the OLED face"
              width={360}
              height={400}
              style={{ objectFit: "cover", width: "100%", height: "400px" }}
              priority
            />
            <div className="image-label">
              <span className="label-arrow">↗</span>
              Meet Rabbit
            </div>
          </div>
        </div>
      </section>

      {/* ========== FEATURES MARQUEE ========== */}
      <section className="marquee-section">
        <div className="marquee">
          <div className="marquee-track">
            {[...Array(2)].map((_, rep) => (
              <span key={rep} style={{ display: "contents" }}>
                <span>Mochi Animations</span>
                <span className="marquee-dot">✦</span>
                <span>Pomodoro Timer</span>
                <span className="marquee-dot">✦</span>
                <span>BLE Dashboard</span>
                <span className="marquee-dot">✦</span>
                <span>Task Manager</span>
                <span className="marquee-dot">✦</span>
                <span>Pet Mode</span>
                <span className="marquee-dot">✦</span>
                <span>Sleep Animations</span>
                <span className="marquee-dot">✦</span>
                <span>Touch Reactive</span>
                <span className="marquee-dot">✦</span>
                <span>ESP32-C3</span>
                <span className="marquee-dot">✦</span>
              </span>
            ))}
          </div>
        </div>
      </section>

      {/* ========== FEATURES ========== */}
      <section className="features" id="features">
        <div className="container">
          <div className="section-header">
            <span className="section-label">FEATURES</span>
            <h2 className="section-title">
              Everything you need to<br />
              <span className="gradient-text">stay productive</span>
            </h2>
            <p className="section-subtitle">
              Built-in tools that work together with your desk companion.
            </p>
          </div>

          <div className="features-grid">
            <div className="feature-card feature-large">
              <div className="feature-icon">🍡</div>
              <div>
                <h3>Mochi Mode</h3>
                <p>
                  Boots into randomized Dasai Mochi animations — 12 expressive
                  emotes cycling on your tiny OLED display. It&apos;s like having a
                  living sticker on your desk.
                </p>
              </div>
            </div>
            <div className="feature-card">
              <div className="feature-icon">🐰</div>
              <h3>Pet Mode</h3>
              <p>
                Physics-based animated eyes that wander, blink, track an
                invisible fly, stargaze, yawn, and eventually fall asleep with
                Zzz bubbles. Touch it for reactions!
              </p>
            </div>
            <div className="feature-card">
              <div className="feature-icon">🍅</div>
              <h3>Pomodoro Timer</h3>
              <p>
                25-min focus sessions with breaks. The display shows a live
                countdown, progress bar, and session count. Start from the
                device or dashboard.
              </p>
            </div>
            <div className="feature-card">
              <div className="feature-icon">📋</div>
              <h3>Task Management</h3>
              <p>
                Send tasks from the web dashboard → Rabbit displays it. Complete
                from web → happy Mochi celebration on screen. Track focus time
                per task.
              </p>
            </div>
            <div className="feature-card">
              <div className="feature-icon">📱</div>
              <h3>BLE Dashboard</h3>
              <p>
                Web Bluetooth connection — no app install needed. Control modes,
                send reactions, manage tasks, sync time, and monitor stats all
                from your browser.
              </p>
            </div>
            <div className="feature-card">
              <div className="feature-icon">👆</div>
              <h3>Touch Reactive</h3>
              <p>
                1 tap = curious, 2 taps = happy, 3 = dizzy, 4 = angry, 5+ =
                mind blown. Long press cycles through Mochi → Pet → Clock modes.
              </p>
            </div>
          </div>
        </div>
      </section>

      {/* ========== HOW IT WORKS ========== */}
      <section className="how-it-works" id="how-it-works">
        <div className="container">
          <div className="section-header">
            <span className="section-label">HOW IT WORKS</span>
            <h2 className="section-title">
              Sits on your desk,<br />
              <span className="gradient-text">keeps you on track</span>
            </h2>
          </div>

          <div className="steps-grid">
            <div className="step-card">
              <div className="step-number">01</div>
              <h3>Plug it in</h3>
              <p>
                Connect via USB-C. Rabbit boots into Mochi mode with randomized
                animations — ready in seconds.
              </p>
            </div>
            <div className="step-card">
              <div className="step-number">02</div>
              <h3>Connect via BLE</h3>
              <p>
                Open the web dashboard in Chrome. Click connect — Rabbit pairs
                instantly via Bluetooth. No app needed.
              </p>
            </div>
            <div className="step-card">
              <div className="step-number">03</div>
              <h3>Get productive</h3>
              <p>
                Send tasks, start focus timers, trigger reactions. Rabbit
                celebrates your wins and keeps you accountable.
              </p>
            </div>
          </div>
        </div>
      </section>

      {/* ========== BOREDOM STAGES ========== */}
      <section className="personality" id="personality">
        <div className="container">
          <div className="section-header">
            <span className="section-label">PERSONALITY</span>
            <h2 className="section-title">It has a life of its own</h2>
            <p className="section-subtitle">
              Leave Rabbit alone and watch its personality unfold through 7
              boredom stages.
            </p>
          </div>

          <div className="stages-timeline">
            {[
              { time: "0–15s", emoji: "😌", title: "Gentle Breathing", desc: "Slow sinusoidal eye movements, subtle breathing animation" },
              { time: "15–30s", emoji: "🪰", title: "Tracking a Fly", desc: "Eyes follow an invisible bouncing fly across the screen" },
              { time: "30–50s", emoji: "🤨", title: "Suspicious", desc: "Squinting and looking around suspiciously" },
              { time: "50–70s", emoji: "✨", title: "Stargazing", desc: "Eyes go wide and look up, sparkle effects" },
              { time: "70–90s", emoji: "😒", title: "Getting Bored", desc: "Heavy eyelids, occasional sigh sounds" },
              { time: "90–120s", emoji: "🥱", title: "Yawning", desc: "Eyes flutter, yawning animations, nodding off" },
              { time: "120s+", emoji: "😴", title: "Deep Sleep", desc: "Eyes barely open, floating Zzz, occasional dream twitches" },
            ].map((stage) => (
              <div className="stage" key={stage.title}>
                <div className="stage-time">{stage.time}</div>
                <div className="stage-content">
                  <div className="stage-emoji">{stage.emoji}</div>
                  <div>
                    <h4>{stage.title}</h4>
                    <p>{stage.desc}</p>
                  </div>
                </div>
              </div>
            ))}
          </div>
        </div>
      </section>

      {/* ========== WHAT'S INSIDE ========== */}
      <section className="whats-inside" id="specs">
        <div className="container">
          <div className="section-header">
            <span className="section-label">WHAT&apos;S INSIDE</span>
            <h2 className="section-title">
              Tiny but <span className="gradient-text">mighty</span>
            </h2>
          </div>

          <div className="specs-grid">
            {[
              { icon: "⚡", label: "ESP32-C3", desc: "RISC-V, WiFi + BLE" },
              { icon: "🖥️", label: '0.96" OLED', desc: "128×64 SSD1306" },
              { icon: "👆", label: "Touch Sensor", desc: "TTP223 capacitive" },
              { icon: "🔊", label: "Speaker", desc: "Piezo buzzer for sounds" },
              { icon: "🔌", label: "USB-C Power", desc: "Plug into any USB port" },
              { icon: "📦", label: "Compact Build", desc: "Fits anywhere on your desk" },
            ].map((spec) => (
              <div className="spec-item" key={spec.label}>
                <div className="spec-icon">{spec.icon}</div>
                <div className="spec-label">{spec.label}</div>
                <div className="spec-desc">{spec.desc}</div>
              </div>
            ))}
          </div>
        </div>
      </section>

      {/* ========== PRICING ========== */}
      <section className="pricing" id="pricing">
        <div className="container">
          <div className="section-header">
            <span className="section-label">✨ BATCH 1 — FOUNDERS PRICING</span>
            <h2 className="section-title">
              Pricing for early supporters<br />
              <span className="gradient-text">(thank youuu 💚)</span>
            </h2>
          </div>

          <div className="pricing-card">
            <div className="pricing-card-inner">
              <div className="pricing-badge">You save ₹1,000</div>

              <div className="pricing-amount">
                <span className="price-current">₹999</span>
                <span className="price-original">₹1,999</span>
                <span className="price-label">one-time</span>
              </div>
              <p className="pricing-note">
                One-time payment, no subscriptions ever
              </p>

              <ul className="pricing-features">
                <li>
                  <CheckIcon />
                  1× Rabbit companion + web dashboard access
                </li>
                <li>
                  <CheckIcon />
                  Only 50 made for Batch 1
                </li>
                <li>
                  <CheckIcon />
                  All firmware updates forever
                </li>
                <li>
                  <CheckIcon />
                  Early features &amp; priority support
                </li>
                <li>
                  <CheckIcon />
                  Big hug &amp; thank you for believing early 🤗
                </li>
              </ul>

              <div className="pricing-batch">
                <div className="batch-info">
                  <span>Founders Batch 1</span>
                  <span className="batch-count">47 of 50 spots left</span>
                </div>
                <div className="batch-bar">
                  <div className="batch-fill" style={{ width: "6%" }} />
                </div>
                <span className="batch-claimed">3 of 50 claimed</span>
              </div>

              <button
                className="btn btn-primary btn-xl"
                id="btn-preorder"
                onClick={handlePreorder}
              >
                Pre-order · Ships in ~ 14 days
              </button>

              <p className="pricing-guarantee">
                💳 Powered by Razorpay · Secure payment
              </p>
            </div>
          </div>
        </div>
      </section>

      {/* ========== FAQ ========== */}
      <section className="faq" id="faq">
        <div className="container">
          <div className="section-header">
            <span className="section-label">FAQ</span>
            <h2 className="section-title">Questions &amp; answers</h2>
          </div>

          <div className="faq-list">
            {[
              {
                q: "What exactly is Rabbit?",
                a: `Rabbit is a tiny desk companion built on ESP32-C3 with a 0.96" OLED display. It shows expressive animated faces, cute Mochi sticker animations, and connects to a web dashboard via Bluetooth for productivity features like Pomodoro timer, task management, and real-time stats. Think of it as a desk pet that also keeps you productive.`,
              },
              {
                q: "Who is this for?",
                a: "Anyone who sits at a desk! Developers, students, gamers, remote workers, designers, freelancers — if you spend time at a computer and want a cute companion to keep you focused and entertained, Rabbit is for you.",
              },
              {
                q: "How does the BLE dashboard work?",
                a: `Open the web dashboard in Chrome (or any Web Bluetooth-enabled browser), click "Connect", and Rabbit pairs instantly via Bluetooth Low Energy. No app install, no WiFi needed. You can control modes, send tasks, trigger emote reactions, start focus timers, and see real-time stats — all from your browser.`,
              },
              {
                q: "What does touch do?",
                a: "Rabbit has a capacitive touch sensor. In Pet mode: 1 tap = curious, 2 taps = happy purr, 3 taps = dizzy, 4 taps = angry, 5+ taps = mind blown. Long press cycles through Mochi → Pet → Clock modes. In Pomodoro mode, tap toggles start/pause. Each reaction has a unique sound and eye animation!",
              },
              {
                q: "How much does it cost? Any subscriptions?",
                a: "Rabbit is ₹999 for Batch 1 founders (regular price ₹1,999). That's a one-time payment — no subscriptions, no monthly fees, no hidden costs. The web dashboard and all future firmware updates are included forever.",
              },
              {
                q: "When does it ship?",
                a: "Batch 1 ships approximately 14 days after your order. Each Rabbit is hand-assembled and tested. You'll receive tracking details and updates along the way.",
              },
              {
                q: "Can I get a refund?",
                a: "If you change your mind before your Rabbit ships, full refund — no questions asked. After delivery, refunds are handled case-by-case for hardware defects. This is a small indie project and every pre-order means a lot!",
              },
              {
                q: "Is the code open source?",
                a: "The firmware and web dashboard source code will be available for tinkerers who want to customize their Rabbit. Hack away!",
              },
            ].map((faq) => (
              <div className="faq-item" key={faq.q} onClick={toggleFaq}>
                <div className="faq-question">
                  <span>{faq.q}</span>
                  <span className="faq-icon">+</span>
                </div>
                <div className="faq-answer">
                  <p>{faq.a}</p>
                </div>
              </div>
            ))}
          </div>
        </div>
      </section>

      {/* ========== ROADMAP ========== */}
      <section className="roadmap" id="roadmap">
        <div className="container">
          <div className="section-header">
            <span className="section-label">ROADMAP</span>
            <h2 className="section-title">What I&apos;m working on</h2>
            <p className="section-subtitle">
              Building in the open — here&apos;s where things are at.
            </p>
          </div>

          <div className="roadmap-timeline">
            {[
              {
                date: "Feb 2026",
                status: "In Progress",
                statusClass: "status-active",
                active: true,
                title: "Rabbit V1",
                desc: "Hardware + firmware + BLE web dashboard working. Mochi animations, Pet mode, Pomodoro, Task management all functional.",
              },
              {
                date: "Feb 2026",
                status: "In Progress",
                statusClass: "status-upcoming",
                active: false,
                title: "3D Printed Enclosure",
                desc: "Custom-designed case that clips onto your monitor bezel or sits on your desk. Multiple color options.",
              },
              {
                date: "Feb 2026",
                status: "In Progress",
                statusClass: "status-upcoming",
                active: false,
                title: "Battery + Expansion",
                desc: "Rechargeable battery so Rabbit can live wire-free. Enhanced speaker for richer sounds and notification tones.",
              },
              {
                date: "May 2026",
                status: "Planned",
                statusClass: "status-upcoming",
                active: false,
                title: "AI Integration",
                desc: "Voice commands, smart scheduling, AI-powered productivity suggestions. Rabbit learns your work patterns.",
              },
            ].map((item) => (
              <div
                className={`roadmap-item ${item.active ? "active" : ""}`}
                key={item.title}
              >
                <div className="roadmap-dot" />
                <div className="roadmap-card">
                  <div className="roadmap-meta">
                    <span className="roadmap-date">{item.date}</span>
                    <span className={`roadmap-status ${item.statusClass}`}>
                      {item.status}
                    </span>
                  </div>
                  <h4>{item.title}</h4>
                  <p>{item.desc}</p>
                </div>
              </div>
            ))}
          </div>
        </div>
      </section>

      {/* ========== FINAL CTA ========== */}
      <section className="final-cta">
        <div className="container">
          <div className="cta-glow" />
          <div className="cta-eyes">
            <div className="cta-eye" />
            <div className="cta-eye" />
          </div>
          <h2>Give your desk a friend.</h2>
          <p>50 spots in Batch 1. Once they&apos;re gone, the price goes up.</p>
          <button className="btn btn-primary btn-xl" onClick={handlePreorder} id="cta-preorder-btn">
            Pre-order for ₹999
            <svg width="16" height="16" viewBox="0 0 16 16" fill="none">
              <path
                d="M3 8h10M9 4l4 4-4 4"
                stroke="currentColor"
                strokeWidth="2"
                strokeLinecap="round"
                strokeLinejoin="round"
              />
            </svg>
          </button>
        </div>
      </section>

      {/* ========== FOOTER ========== */}
      <footer className="footer">
        <div className="container">
          <div className="footer-inner">
            <div className="footer-brand">
              <span className="logo-icon">🐰</span>
              <span className="logo-text">Rabbit</span>
            </div>
            <div className="footer-links">
              <a href="#features" onClick={(e) => { e.preventDefault(); scrollTo("features"); }}>Features</a>
              <a href="#pricing" onClick={(e) => { e.preventDefault(); scrollTo("pricing"); }}>Pricing</a>
              <a href="#faq" onClick={(e) => { e.preventDefault(); scrollTo("faq"); }}>FAQ</a>
              <a href="#roadmap" onClick={(e) => { e.preventDefault(); scrollTo("roadmap"); }}>Roadmap</a>
            </div>
          </div>
          <div className="footer-bottom">
            <p>© 2026 Rabbit. All rights reserved.</p>
          </div>
        </div>
      </footer>

      {/* ========== TOAST ========== */}
      <div
        className={`toast ${toastType} ${!toastVisible ? "hidden" : ""}`}
        id="toast"
      >
        {toastMessage}
      </div>

      {/* ========== ORDER FORM MODAL ========== */}
      <OrderFormModal
        isOpen={isModalOpen}
        onClose={() => setIsModalOpen(false)}
        onSuccess={handlePaymentSuccess}
        onError={handlePaymentError}
      />

      {/* ========== PAYMENT SUCCESS OVERLAY ========== */}
      {showSuccess && (
        <div className="success-overlay">
          <div className="success-card">
            <div className="success-icon">🎉</div>
            <h2>Welcome to the family!</h2>
            <p>
              Your Rabbit is being prepared with love. We&apos;ll send you updates
              and tracking info soon.
            </p>
            <p className="success-payment-id">Payment ID: {paymentId}</p>
            <button
              className="success-close-btn"
              onClick={() => setShowSuccess(false)}
              id="success-close-btn"
            >
              Awesome! 🐰
            </button>
          </div>
        </div>
      )}
    </>
  );
}
