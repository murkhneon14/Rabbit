"use client";

import { useState, useEffect, useRef } from "react";

declare global {
    interface Window {
        Razorpay: new (options: RazorpayOptions) => RazorpayInstance;
    }
}

interface RazorpayOptions {
    key: string;
    amount: number;
    currency: string;
    name: string;
    description: string;
    order_id: string;
    handler: (response: RazorpayResponse) => void;
    prefill: {
        name: string;
        email: string;
        contact: string;
    };
    theme: {
        color: string;
    };
    modal: {
        ondismiss: () => void;
    };
}

interface RazorpayInstance {
    open: () => void;
    on: (event: string, handler: (response: { error: { description: string } }) => void) => void;
}

interface RazorpayResponse {
    razorpay_payment_id: string;
    razorpay_order_id: string;
    razorpay_signature: string;
}

interface OrderFormModalProps {
    isOpen: boolean;
    onClose: () => void;
    onSuccess: (paymentId: string) => void;
    onError: (message: string) => void;
}

interface FormData {
    fullName: string;
    phone: string;
    email: string;
    addressLine1: string;
    addressLine2: string;
    city: string;
    state: string;
    pincode: string;
}

interface FormErrors {
    fullName?: string;
    phone?: string;
    email?: string;
    addressLine1?: string;
    city?: string;
    state?: string;
    pincode?: string;
}

export default function OrderFormModal({
    isOpen,
    onClose,
    onSuccess,
    onError,
}: OrderFormModalProps) {
    const [formData, setFormData] = useState<FormData>({
        fullName: "",
        phone: "",
        email: "",
        addressLine1: "",
        addressLine2: "",
        city: "",
        state: "",
        pincode: "",
    });

    const [errors, setErrors] = useState<FormErrors>({});
    const [isSubmitting, setIsSubmitting] = useState(false);
    const overlayRef = useRef<HTMLDivElement>(null);

    // Close on escape
    useEffect(() => {
        const handleKeyDown = (e: KeyboardEvent) => {
            if (e.key === "Escape" && isOpen) onClose();
        };
        window.addEventListener("keydown", handleKeyDown);
        return () => window.removeEventListener("keydown", handleKeyDown);
    }, [isOpen, onClose]);

    // Lock body scroll
    useEffect(() => {
        if (isOpen) {
            document.body.style.overflow = "hidden";
        } else {
            document.body.style.overflow = "";
        }
        return () => {
            document.body.style.overflow = "";
        };
    }, [isOpen]);

    const handleChange = (
        e: React.ChangeEvent<HTMLInputElement | HTMLTextAreaElement>
    ) => {
        const { name, value } = e.target;
        setFormData((prev) => ({ ...prev, [name]: value }));
        // Clear error on change
        if (errors[name as keyof FormErrors]) {
            setErrors((prev) => ({ ...prev, [name]: undefined }));
        }
    };

    const validate = (): boolean => {
        const newErrors: FormErrors = {};

        if (!formData.fullName.trim()) newErrors.fullName = "Name is required";
        if (!formData.phone.trim()) {
            newErrors.phone = "Phone number is required";
        } else if (!/^[6-9]\d{9}$/.test(formData.phone.trim())) {
            newErrors.phone = "Enter a valid 10-digit Indian phone number";
        }
        if (
            formData.email &&
            !/^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(formData.email.trim())
        ) {
            newErrors.email = "Enter a valid email address";
        }
        if (!formData.addressLine1.trim())
            newErrors.addressLine1 = "Address is required";
        if (!formData.city.trim()) newErrors.city = "City is required";
        if (!formData.state.trim()) newErrors.state = "State is required";
        if (!formData.pincode.trim()) {
            newErrors.pincode = "PIN code is required";
        } else if (!/^\d{6}$/.test(formData.pincode.trim())) {
            newErrors.pincode = "Enter a valid 6-digit PIN code";
        }

        setErrors(newErrors);
        return Object.keys(newErrors).length === 0;
    };

    const loadRazorpayScript = (): Promise<boolean> => {
        return new Promise((resolve) => {
            if (typeof window.Razorpay !== "undefined") {
                resolve(true);
                return;
            }
            const script = document.createElement("script");
            script.src = "https://checkout.razorpay.com/v1/checkout.js";
            script.onload = () => resolve(true);
            script.onerror = () => resolve(false);
            document.head.appendChild(script);
        });
    };

    const handleSubmit = async (e: React.FormEvent) => {
        e.preventDefault();
        if (!validate()) return;

        setIsSubmitting(true);

        try {
            // Step 1: Create Razorpay order on the server
            const orderRes = await fetch("/api/create-order", {
                method: "POST",
                headers: { "Content-Type": "application/json" },
                body: JSON.stringify({
                    amount: 999, // amount in INR
                    customerDetails: {
                        name: formData.fullName.trim(),
                        phone: formData.phone.trim(),
                        email: formData.email.trim(),
                        address: {
                            line1: formData.addressLine1.trim(),
                            line2: formData.addressLine2.trim(),
                            city: formData.city.trim(),
                            state: formData.state.trim(),
                            pincode: formData.pincode.trim(),
                        },
                    },
                }),
            });

            const orderData = await orderRes.json();

            if (!orderRes.ok) {
                throw new Error(orderData.error || "Failed to create order");
            }

            // Step 2: Load Razorpay
            const scriptLoaded = await loadRazorpayScript();
            if (!scriptLoaded) {
                throw new Error("Failed to load payment system");
            }

            // Step 3: Open Razorpay checkout
            const options: RazorpayOptions = {
                key: process.env.NEXT_PUBLIC_RAZORPAY_KEY_ID || "",
                amount: orderData.amount,
                currency: orderData.currency,
                name: "Rabbit",
                description: "Rabbit Desk Companion — Batch 1 (Founders)",
                order_id: orderData.orderId,
                handler: async function (response: RazorpayResponse) {
                    try {
                        // Step 4: Verify payment on server
                        const verifyRes = await fetch("/api/verify-payment", {
                            method: "POST",
                            headers: { "Content-Type": "application/json" },
                            body: JSON.stringify({
                                razorpay_order_id: response.razorpay_order_id,
                                razorpay_payment_id: response.razorpay_payment_id,
                                razorpay_signature: response.razorpay_signature,
                            }),
                        });

                        const verifyData = await verifyRes.json();

                        if (verifyRes.ok && verifyData.verified) {
                            onSuccess(response.razorpay_payment_id);
                            onClose();
                        } else {
                            onError("Payment verification failed. Please contact support.");
                        }
                    } catch {
                        onError("Payment verification failed. Please contact support.");
                    }
                    setIsSubmitting(false);
                },
                prefill: {
                    name: formData.fullName.trim(),
                    email: formData.email.trim(),
                    contact: formData.phone.trim(),
                },
                theme: {
                    color: "#22c55e",
                },
                modal: {
                    ondismiss: function () {
                        setIsSubmitting(false);
                        onError("Payment cancelled");
                    },
                },
            };

            const rzp = new window.Razorpay(options);
            rzp.on("payment.failed", function (response: { error: { description: string } }) {
                setIsSubmitting(false);
                onError(response.error.description || "Payment failed");
            });
            rzp.open();
        } catch (err: unknown) {
            setIsSubmitting(false);
            const message =
                err instanceof Error ? err.message : "Something went wrong";
            onError(message);
        }
    };

    if (!isOpen) return null;

    return (
        <div
            className="modal-overlay"
            ref={overlayRef}
            onClick={(e) => {
                if (e.target === overlayRef.current) onClose();
            }}
        >
            <div className="modal-container">
                <div className="modal-header">
                    <div className="modal-header-content">
                        <h2>Shipping Details</h2>
                        <p>Where should we deliver your Rabbit?</p>
                    </div>
                    <button
                        className="modal-close"
                        onClick={onClose}
                        aria-label="Close"
                        id="modal-close-btn"
                    >
                        ✕
                    </button>
                </div>

                <div className="modal-body">
                    {/* Order Summary */}
                    <div className="modal-order-summary">
                        <span className="modal-order-emoji">🐰</span>
                        <div className="modal-order-details">
                            <h3>Rabbit Desk Companion</h3>
                            <span className="modal-order-price">₹999 · Founders Batch 1</span>
                        </div>
                    </div>

                    <form onSubmit={handleSubmit} noValidate>
                        {/* Personal Info */}
                        <div className="form-section-title">Personal Information</div>

                        <div className="form-group">
                            <label className="form-label" htmlFor="fullName">
                                Full Name <span className="required">*</span>
                            </label>
                            <input
                                type="text"
                                id="fullName"
                                name="fullName"
                                className={`form-input ${errors.fullName ? "error" : ""}`}
                                placeholder="John Doe"
                                value={formData.fullName}
                                onChange={handleChange}
                                autoFocus
                            />
                            {errors.fullName && (
                                <div className="form-error show">{errors.fullName}</div>
                            )}
                        </div>

                        <div className="form-row">
                            <div className="form-group">
                                <label className="form-label" htmlFor="phone">
                                    Phone Number <span className="required">*</span>
                                </label>
                                <input
                                    type="tel"
                                    id="phone"
                                    name="phone"
                                    className={`form-input ${errors.phone ? "error" : ""}`}
                                    placeholder="9876543210"
                                    maxLength={10}
                                    value={formData.phone}
                                    onChange={handleChange}
                                />
                                {errors.phone && (
                                    <div className="form-error show">{errors.phone}</div>
                                )}
                            </div>

                            <div className="form-group">
                                <label className="form-label" htmlFor="email">
                                    Email
                                </label>
                                <input
                                    type="email"
                                    id="email"
                                    name="email"
                                    className={`form-input ${errors.email ? "error" : ""}`}
                                    placeholder="john@example.com"
                                    value={formData.email}
                                    onChange={handleChange}
                                />
                                {errors.email && (
                                    <div className="form-error show">{errors.email}</div>
                                )}
                            </div>
                        </div>

                        <div className="form-divider" />

                        {/* Shipping Address */}
                        <div className="form-section-title">Shipping Address</div>

                        <div className="form-group">
                            <label className="form-label" htmlFor="addressLine1">
                                Address Line 1 <span className="required">*</span>
                            </label>
                            <input
                                type="text"
                                id="addressLine1"
                                name="addressLine1"
                                className={`form-input ${errors.addressLine1 ? "error" : ""}`}
                                placeholder="House/Flat No, Building, Street"
                                value={formData.addressLine1}
                                onChange={handleChange}
                            />
                            {errors.addressLine1 && (
                                <div className="form-error show">{errors.addressLine1}</div>
                            )}
                        </div>

                        <div className="form-group">
                            <label className="form-label" htmlFor="addressLine2">
                                Address Line 2
                            </label>
                            <input
                                type="text"
                                id="addressLine2"
                                name="addressLine2"
                                className="form-input"
                                placeholder="Area, Landmark (optional)"
                                value={formData.addressLine2}
                                onChange={handleChange}
                            />
                        </div>

                        <div className="form-row">
                            <div className="form-group">
                                <label className="form-label" htmlFor="city">
                                    City <span className="required">*</span>
                                </label>
                                <input
                                    type="text"
                                    id="city"
                                    name="city"
                                    className={`form-input ${errors.city ? "error" : ""}`}
                                    placeholder="Mumbai"
                                    value={formData.city}
                                    onChange={handleChange}
                                />
                                {errors.city && (
                                    <div className="form-error show">{errors.city}</div>
                                )}
                            </div>

                            <div className="form-group">
                                <label className="form-label" htmlFor="state">
                                    State <span className="required">*</span>
                                </label>
                                <input
                                    type="text"
                                    id="state"
                                    name="state"
                                    className={`form-input ${errors.state ? "error" : ""}`}
                                    placeholder="Maharashtra"
                                    value={formData.state}
                                    onChange={handleChange}
                                />
                                {errors.state && (
                                    <div className="form-error show">{errors.state}</div>
                                )}
                            </div>
                        </div>

                        <div className="form-group">
                            <label className="form-label" htmlFor="pincode">
                                PIN Code <span className="required">*</span>
                            </label>
                            <input
                                type="text"
                                id="pincode"
                                name="pincode"
                                className={`form-input ${errors.pincode ? "error" : ""}`}
                                placeholder="400001"
                                maxLength={6}
                                value={formData.pincode}
                                onChange={handleChange}
                            />
                            {errors.pincode && (
                                <div className="form-error show">{errors.pincode}</div>
                            )}
                        </div>

                        <button
                            type="submit"
                            className="modal-submit-btn"
                            disabled={isSubmitting}
                            id="btn-pay-now"
                        >
                            {isSubmitting ? (
                                <>
                                    <span className="btn-spinner" />
                                    Processing...
                                </>
                            ) : (
                                <>
                                    💳 Pay ₹999 &amp; Place Order
                                    <svg
                                        width="16"
                                        height="16"
                                        viewBox="0 0 16 16"
                                        fill="none"
                                    >
                                        <path
                                            d="M3 8h10M9 4l4 4-4 4"
                                            stroke="currentColor"
                                            strokeWidth="2"
                                            strokeLinecap="round"
                                            strokeLinejoin="round"
                                        />
                                    </svg>
                                </>
                            )}
                        </button>
                    </form>

                    <p className="modal-footer-note">
                        🔒 Secured by Razorpay · Your data is encrypted
                    </p>
                </div>
            </div>
        </div>
    );
}
