const API = "http://localhost:8080";

const sample = {
    certID: "BNMIT-2026-CSE-010",
    studentName: "Nityashree",
    universityName: "BNMIT",
    degreeType: "B.E.",
    major: "Computer Science",
    issueDate: "2026-05-13",
    gpa: "9.80",
};

function formToObject(form) {
    return Object.fromEntries(new FormData(form).entries());
}

function fillForm(form, values) {
    Object.entries(values).forEach(([key, value]) => {
        const input = form.elements[key];
        if (input) input.value = value;
    });
}

function showToast(message) {
    const toast = document.getElementById("toast");
    toast.textContent = message;
    toast.classList.remove("hidden");
    clearTimeout(showToast.timer);
    showToast.timer = setTimeout(() => toast.classList.add("hidden"), 3200);
}

async function api(path, options = {}) {
    const res = await fetch(`${API}${path}`, {
        headers: { "Content-Type": "application/json", ...(options.headers || {}) },
        ...options,
    });
    const data = await res.json();
    if (!res.ok) throw new Error(data.error || "Request failed");
    return data;
}

function setOutput(id, value) {
    document.getElementById(id).textContent =
        typeof value === "string" ? value : JSON.stringify(value, null, 2);
}

async function issueCertificate(event) {
    event.preventDefault();
    const payload = formToObject(event.currentTarget);
    setOutput("issueOutput", "Issuing certificate, hashing, signing, and mining block...");

    try {
        const data = await api("/api/issue", {
            method: "POST",
            body: JSON.stringify(payload),
        });
        setOutput("issueOutput", data.output);
        setOutput("qrOutput", data.qrPayload || "QR payload not generated.");
        fillForm(document.getElementById("verifyForm"), payload);
        showToast("Certificate issued and mined.");
        await refreshAll();
    } catch (err) {
        setOutput("issueOutput", err.message);
        showToast(err.message);
    }
}

async function verifyFields(event) {
    event.preventDefault();
    const payload = formToObject(event.currentTarget);
    setOutput("verifyOutput", "Running C++ forensic verification...");

    try {
        const data = await api("/api/verify_fields", {
            method: "POST",
            body: JSON.stringify(payload),
        });
        renderVerdict(data);
        setOutput("verifyOutput", data.raw);
        showToast(data.authentic ? "Certificate verified." : "Tampering detected.");
        await refreshAll();
    } catch (err) {
        setOutput("verifyOutput", err.message);
        showToast(err.message);
    }
}

function renderVerdict(data) {
    const verdict = document.getElementById("verdict");
    verdict.className = `verdict ${data.authentic ? "pass" : "fail"}`;
    verdict.textContent = data.authentic
        ? "AUTHENTIC: blockchain, hash, signature, and fields match."
        : `TAMPERED: risk score ${data.riskScore}%`;
}

async function refreshStats() {
    const data = await api("/api/analytics");
    document.getElementById("statCertificates").textContent = data.total_certificates;
    document.getElementById("statFraud").textContent = data.fraud_events;
    document.getElementById("statHealth").textContent = data.health_score;
}

async function refreshLedger() {
    const data = await api("/api/certificates");
    const list = document.getElementById("ledgerList");

    if (!data.certificates.length) {
        list.innerHTML = `<div class="record"><div><strong>No certificates issued yet</strong><small>Use the issue form to create the first blockchain record.</small></div></div>`;
        return;
    }

    list.innerHTML = data.certificates.reverse().map(cert => `
        <article class="record">
            <div>
                <strong>${escapeHtml(cert.certID)} · ${escapeHtml(cert.studentName)}</strong>
                <small>${escapeHtml(cert.universityName)} · ${escapeHtml(cert.degreeType)} · ${escapeHtml(cert.major)} · GPA ${escapeHtml(cert.gpa)}</small>
                <small>SHA256: ${escapeHtml(cert.pdfHash.slice(0, 28))}...</small>
            </div>
            <button class="button secondary compact" data-cert="${escapeHtml(cert.certID)}">Load</button>
        </article>
    `).join("");

    list.querySelectorAll("button[data-cert]").forEach(button => {
        button.addEventListener("click", () => loadCertificate(button.dataset.cert));
    });
}

async function loadCertificate(certID) {
    const data = await api(`/api/verify?id=${encodeURIComponent(certID)}`);
    const cert = data.certificate;
    fillForm(document.getElementById("verifyForm"), cert);
    setOutput("qrOutput", data.qrPayload || "QR payload not found.");
    showToast(`Loaded ${certID}`);
}

async function refreshAudit() {
    const data = await api("/api/activity");
    const list = document.getElementById("auditList");
    if (!data.logs.length) {
        list.innerHTML = `<div class="audit-item"><strong>No audit activity yet</strong><small>Issue or verify a certificate to create audit evidence.</small></div>`;
        return;
    }

    list.innerHTML = data.logs.reverse().map(log => {
        const parts = log.split("|");
        const title = parts.length >= 4 ? `${parts[2]} · ${parts[3]}` : "Audit Event";
        return `<article class="audit-item"><strong>${escapeHtml(title)}</strong><small>${escapeHtml(log)}</small></article>`;
    }).join("");
}

async function refreshAll() {
    await Promise.all([refreshStats(), refreshLedger(), refreshAudit()]);
}

function escapeHtml(value) {
    return String(value)
        .replaceAll("&", "&amp;")
        .replaceAll("<", "&lt;")
        .replaceAll(">", "&gt;")
        .replaceAll('"', "&quot;")
        .replaceAll("'", "&#039;");
}

document.addEventListener("DOMContentLoaded", async () => {
    const issueForm = document.getElementById("issueForm");
    const verifyForm = document.getElementById("verifyForm");

    issueForm.addEventListener("submit", issueCertificate);
    verifyForm.addEventListener("submit", verifyFields);

    document.getElementById("fillSampleIssue").addEventListener("click", () => {
        fillForm(issueForm, sample);
        fillForm(verifyForm, sample);
        showToast("Sample data loaded.");
    });

    document.getElementById("tamperSample").addEventListener("click", () => {
        fillForm(verifyForm, { ...sample, studentName: "Nitya Shree", gpa: "9.95" });
        showToast("Tampered values loaded.");
    });

    document.getElementById("refreshLedger").addEventListener("click", refreshLedger);
    document.getElementById("refreshAudit").addEventListener("click", refreshAudit);

    fillForm(issueForm, sample);
    fillForm(verifyForm, sample);
    await refreshAll();
});
