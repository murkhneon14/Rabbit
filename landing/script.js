// ============================================
// 🐰 Rabbit Landing Page — Script
// ============================================

// ======== NAVBAR SCROLL ========
const navbar = document.getElementById('navbar');
let lastScroll = 0;

window.addEventListener('scroll', () => {
    const currentScroll = window.scrollY;
    if (currentScroll > 50) {
        navbar.classList.add('scrolled');
    } else {
        navbar.classList.remove('scrolled');
    }
    lastScroll = currentScroll;
});

// ======== FAQ TOGGLE ========
function toggleFaq(item) {
    // Close other open items
    document.querySelectorAll('.faq-item.open').forEach(el => {
        if (el !== item) el.classList.remove('open');
    });
    item.classList.toggle('open');
}

// ======== SCROLL ANIMATIONS ========
const observerOptions = {
    root: null,
    threshold: 0.1,
    rootMargin: '0px 0px -40px 0px'
};

const observer = new IntersectionObserver((entries) => {
    entries.forEach((entry, index) => {
        if (entry.isIntersecting) {
            // Stagger the animation delay
            const siblings = entry.target.parentElement.children;
            const idx = Array.from(siblings).indexOf(entry.target);
            entry.target.style.transitionDelay = `${idx * 0.1}s`;
            entry.target.classList.add('visible');
            observer.unobserve(entry.target);
        }
    });
}, observerOptions);

// Observe all animatable elements
document.addEventListener('DOMContentLoaded', () => {
    const elements = document.querySelectorAll(
        '.feature-card, .step-card, .spec-item, .roadmap-item, .stage'
    );
    elements.forEach(el => observer.observe(el));
});

// ======== SMOOTH SCROLL FOR NAV LINKS ========
document.querySelectorAll('a[href^="#"]').forEach(anchor => {
    anchor.addEventListener('click', function (e) {
        e.preventDefault();
        const target = document.querySelector(this.getAttribute('href'));
        if (target) {
            target.scrollIntoView({
                behavior: 'smooth',
                block: 'start'
            });
        }
    });
});

// ======== RAZORPAY INTEGRATION ========
function handlePreorder() {
    // Razorpay integration — replace with your actual key
    const RAZORPAY_KEY = 'rzp_live_SI56Z1R79a6nVp'; // Replace with your Razorpay key

    const options = {
        key: RAZORPAY_KEY,
        amount: 99900, // ₹1,999 in paise
        currency: 'INR',
        name: 'Rabbit',
        description: 'Rabbit Desk Companion — Batch 1 (Founders)',
        image: 'images/rabbit-hero-1.jpeg',
        handler: function (response) {
            showToast('🎉 Payment successful! Welcome to the Rabbit family!', 'success');
            console.log('Payment ID:', response.razorpay_payment_id);

            // TODO: Send payment confirmation to your backend
            // fetch('/api/order', {
            //     method: 'POST',
            //     body: JSON.stringify({
            //         paymentId: response.razorpay_payment_id,
            //         amount: 1999
            //     })
            // });
        },
        prefill: {
            name: '',
            email: '',
            contact: ''
        },
        theme: {
            color: '#22c55e'
        },
        modal: {
            ondismiss: function () {
                showToast('Payment cancelled', 'error');
            }
        }
    };

    // Check if Razorpay script is loaded
    if (typeof Razorpay !== 'undefined') {
        const rzp = new Razorpay(options);
        rzp.open();
    } else {
        // Load Razorpay script dynamically
        const script = document.createElement('script');
        script.src = 'https://checkout.razorpay.com/v1/checkout.js';
        script.onload = () => {
            const rzp = new Razorpay(options);
            rzp.open();
        };
        script.onerror = () => {
            showToast('Payment system loading failed. Please try again.', 'error');
        };
        document.head.appendChild(script);
    }
}

// ======== TOAST ========
function showToast(message, type = 'info') {
    const toast = document.getElementById('toast');
    if (!toast) return;
    toast.textContent = message;
    toast.className = `toast ${type}`;
    setTimeout(() => toast.classList.add('hidden'), 4000);
}

// ======== IMAGE PLACEHOLDER ========
// If images don't exist, show a nice placeholder
document.addEventListener('DOMContentLoaded', () => {
    document.querySelectorAll('.hero-image-card img').forEach(img => {
        img.onerror = function () {
            this.style.display = 'none';
            const placeholder = document.createElement('div');
            placeholder.style.cssText = `
                width: 100%;
                height: 400px;
                background: linear-gradient(135deg, #0d0d0d 0%, #1a1a1a 100%);
                display: flex;
                flex-direction: column;
                align-items: center;
                justify-content: center;
                gap: 16px;
                color: #666;
                font-size: 0.85rem;
            `;

            // Draw cute rabbit eyes placeholder
            const eyes = document.createElement('div');
            eyes.style.cssText = `
                display: flex;
                gap: 16px;
            `;
            const leftEye = document.createElement('div');
            leftEye.style.cssText = `
                width: 28px;
                height: 36px;
                background: #22c55e;
                border-radius: 8px;
                box-shadow: 0 0 20px rgba(34, 197, 94, 0.3);
                animation: blink-eye 4s ease-in-out infinite;
            `;
            const rightEye = leftEye.cloneNode();
            eyes.appendChild(leftEye);
            eyes.appendChild(rightEye);

            const label = document.createElement('span');
            label.textContent = '📷 Add product photo';
            label.style.cssText = 'color: #444; font-size: 0.8rem;';

            placeholder.appendChild(eyes);
            placeholder.appendChild(label);
            this.parentNode.insertBefore(placeholder, this);
        };
    });
});
